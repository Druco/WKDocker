/*
 *  Copyright (C) 2025 Bruce Anderson <bcom@andtru.org>
 *  Copyright (C) 2026 Eduard Litovskikh <erfea.tux@gmail.com>
 *
 * This is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This software is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this software; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307,
 * USA.
 */

/*
 * The DockerDaemon class is the heart of the WKDocker system which also
 * includes the kwin script that talks to the kwin compositor and the
 * TrayItem class which handles the SystemTray icon input and output,
 * one instance for each window (up to 10) docked to the SystemTray.
 *
 * The DockerDaemon will typically be spawned at login by autostart
 * or systemd. It then waits for notification from the kwin script
 * that the user has requested that a window be docked. It then
 * spawns a TrayItem instance which creates the actual icon.
 */

#include "dockerdaemon.h"
#include "trayitem.h"
#include "constants.h"
#include <memory>
#include <utility>
#include <QtDBus/QDBusInterface>
#include <QWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QApplication>
#include <QIcon>
#include <QDebug>
#include <new>
#include <QDir>
#include <QFile>
#include <QByteArray>
#include <QDateTime>

#include "defaultshortcutinvoker.h"
#include "defaulttrayitemfactory.h"
#include "logging.h"
#include "configsettings.h"

/* Constructor */
DockerDaemon::DockerDaemon(QWidget *parent,
                           std::unique_ptr<TrayItemFactoryInterface> trayFactory,
                           std::unique_ptr<ShortcutInvokerInterface> shortcutInvoker)
    : QObject(parent)
    , m_configFile(QSettings())
    , m_registeredDbus(false)
    , m_trayItemFactory(trayFactory ? std::move(trayFactory) : std::make_unique<DefaultTrayItemFactory>())
    , m_shortcutInvoker(shortcutInvoker ? std::move(shortcutInvoker) : std::make_unique<DefaultShortcutInvoker>())
{
    // Setup the DBus connection interface
    auto connection = QDBusConnection::sessionBus();

    if (!connection.isConnected()) {
        qWarning("Cannot connect to the D-Bus session bus.\n"
                 "To start it, run:\n"
                 "\teval `dbus-launch --auto-syntax`\n");
        return;
    }
    for (int i=0; i<NUM_SLOTS; i++) {
        m_dockedWindows[i] = nullptr;
    }

    // Cleanup old temporary icon files from previous runs
    cleanupOldTempIcons();

    m_configFileName = m_configFile.fileName();
    m_configFileFormat = m_configFile.format();

    // register DBus object at org.kde.myapp/foobar
    bool ok = QDBusConnection::sessionBus().registerService("org.andtru.wkdocker");
    if (ok) {
        ok = QDBusConnection::sessionBus().registerObject("/docker", this, QDBusConnection::ExportScriptableContents);
    }
    m_registeredDbus = ok;

    // Prepare retry timer for robust invoker notifications: sometimes the
    // QDBus service used to synthesize a global hotkey isn't immediately
    // available. Retry a few times to improve reliability in transient
    // environments (session startup, slow desktops).
    m_shortcutRetryTimer = new QTimer(this);
    m_shortcutRetryTimer->setInterval(SHORTCUT_RETRY_INTERVAL_MS);
    connect(m_shortcutRetryTimer, &QTimer::timeout, this, &DockerDaemon::tryInvokeShortcutRetry);

    // Enqueue a RescanWindows command to ask the KWin script to check existing
    // windows and auto-dock any that match saved configuration. This handles
    // the case where the daemon restarted while windows are already running.
    if (m_registeredDbus) {
        const CommandStruct c = {-1, RescanWindows};
        m_commandQueue.enqueue(c);
        invokeShortcut();
    }

    WKDocker::Logging::logInfo(QStringLiteral("DockerDaemon constructed; dbus registered=%1").arg(m_registeredDbus));
}

// Deconstructor
DockerDaemon::~DockerDaemon()
{
    if (m_registeredDbus) {
        QDBusConnection::sessionBus().unregisterObject("/docker");
        QDBusConnection::sessionBus().unregisterService("org.andtru.wkdocker");
        m_registeredDbus = false;
    }

    // Cleanup any remaining docked windows to avoid leaks in tests
    for (int i = 0; i < NUM_SLOTS; ++i) {
        if (m_dockedWindows[i]) {
            delete m_dockedWindows[i]->config;
            delete m_dockedWindows[i]->item;
            delete m_dockedWindows[i];
            m_dockedWindows[i] = nullptr;
        }
    }
}

/*
 * cleanupOldTempIcons
 * Remove temporary icon files older than 7 days to prevent disk bloat.
 */
void DockerDaemon::cleanupOldTempIcons()
{
    QString tempDirPath = QDir::tempPath() + "/wkdocker/icons";
    QDir tempDir(tempDirPath);

    if (!tempDir.exists()) {
        return;
    }

    QDateTime sevenDaysAgo = QDateTime::currentDateTime().addDays(-7);
    QFileInfoList entries = tempDir.entryInfoList(QDir::Files);

    for (const QFileInfo &entry : entries) {
        if (entry.lastModified() < sevenDaysAgo) {
            QFile::remove(entry.absoluteFilePath());
        }
    }
}

/*
 * addNewWindow
 * In response to a DBus call from the kwin script, setup the applet configuration
 * from saved configuration file and/or system defaults and spawn an instance of
 * TrayItem to provide the SystemTray icon and user I/O. Then update the configuration
 * to the kwin script so it knows how to react.
 */
void DockerDaemon::addNewWindow(int slotIndex, QString windowName, QString windowTitle)
{
    if (slotIndex == ALREADY_DOCKED) {
        QMessageBox::critical(0, qApp->applicationName(), "Window already docked");
        return;
    } else if (slotIndex == SLOTS_FULL) {
        QMessageBox::critical(0, qApp->applicationName(), "Maximum number of windows already docked");
        return;
    } else if (slotIndex == NOT_NORMAL_WINDOW) {
        QMessageBox::critical(0, qApp->applicationName(), "Selected window isn't a normal window");
        return;
    } else if (slotIndex < 0 || slotIndex >= NUM_SLOTS)
        return;

    DockedWindow *currentWindow = new DockedWindow;
    currentWindow->config = new ConfigSettings(m_configFile, windowName);
    currentWindow->item = m_trayItemFactory->create(slotIndex, windowName, windowTitle, currentWindow->config);

    if (!currentWindow->item) {
        // Factory declined to create a GUI object (useful for headless tests).
        // Clean up the config we created and do not register the docked window.
        delete currentWindow->config;
        delete currentWindow;
        // Still notify the kwin script that a setup is available for this slot.
        updateConfiguration(slotIndex);
        return;
    }

    // Try to set icon from theme (fallback)
    currentWindow->item->setWindowIconFromFile(QString(), windowName);

    m_dockedWindows[slotIndex] = currentWindow;
    connect(currentWindow->item, SIGNAL(about()), this, SLOT(about()));
    connect(currentWindow->item, SIGNAL(updateConfiguration(int)), this, SLOT(updateConfiguration(int)));
    connect(currentWindow->item, SIGNAL(closeWindow(int)), this, SLOT(closeWindow(int)));
    connect(currentWindow->item, SIGNAL(doUndockAll()), this, SLOT(doUndockAll()));
    connect(currentWindow->item, SIGNAL(doUndock(int)), this, SLOT(doUndock(int)));
    connect(currentWindow->item, SIGNAL(toggleHideShow(int)), this, SLOT(toggleHideShow(int)));

    updateConfiguration(slotIndex);

    // Mark this application to auto-dock on future launches with this specific caption
    currentWindow->config->setConfigItem(AUTODOCK_KEY, true);
    currentWindow->config->setConfigItem(DOCKED_CAPTION_KEY, windowTitle);
    currentWindow->config->saveSettingsApp();
}

/*
 * setWindowIcon
 * Called from KWin script to set the window icon after the dock is created.
 * Saves the icon from base64 and sets it on the TrayItem.
 */
void DockerDaemon::setWindowIcon(int slotIndex, QString iconBase64)
{
    WKDocker::Logging::logInfo(QStringLiteral("setWindowIcon called: slot=%1, base64 length=%2")
        .arg(slotIndex).arg(iconBase64.length()));

    if (slotIndex < 0 || slotIndex >= NUM_SLOTS) {
        WKDocker::Logging::logWarn(QStringLiteral("setWindowIcon: invalid slot index %1").arg(slotIndex));
        return;
    }
    if (!m_dockedWindows[slotIndex]) {
        WKDocker::Logging::logWarn(QStringLiteral("setWindowIcon: m_dockedWindows[%1] is NULL").arg(slotIndex));
        return;
    }
    if (!m_dockedWindows[slotIndex]->item) {
        WKDocker::Logging::logWarn(QStringLiteral("setWindowIcon: item for slot %1 is NULL").arg(slotIndex));
        return;
    }

    QString iconPath = saveWindowIconToFile(iconBase64, slotIndex, m_dockedWindows[slotIndex]->config->windowName());
    WKDocker::Logging::logInfo(QStringLiteral("setWindowIcon: iconPath returned='%1'").arg(iconPath));
    m_dockedWindows[slotIndex]->item->setWindowIconFromFile(iconPath, m_dockedWindows[slotIndex]->config->windowName());
}

/*
 * setWindowIconFromWindow
 * Called from KWin script to set the window icon.
 * On X11: tries to get icon via KWindowInfo
 * On Wayland: falls back to theme icon using resourceClass
 */
void DockerDaemon::setWindowIconFromWindow(int slotIndex, const QString &resourceClass)
{
    WKDocker::Logging::logInfo(QStringLiteral("setWindowIconFromWindow called: slot=%1, resourceClass=%2")
        .arg(slotIndex).arg(resourceClass));

    if (slotIndex < 0 || slotIndex >= NUM_SLOTS) {
        WKDocker::Logging::logWarn(QStringLiteral("setWindowIconFromWindow: invalid slot index %1").arg(slotIndex));
        return;
    }
    if (!m_dockedWindows[slotIndex]) {
        WKDocker::Logging::logWarn(QStringLiteral("setWindowIconFromWindow: m_dockedWindows[%1] is NULL").arg(slotIndex));
        return;
    }
    if (!m_dockedWindows[slotIndex]->item) {
        WKDocker::Logging::logWarn(QStringLiteral("setWindowIconFromWindow: item for slot %1 is NULL").arg(slotIndex));
        return;
    }

    // On Wayland, we cannot get window-specific icons (like favicons) from clients.
    // The protocol doesn't support it. We'll fall back to theme icon which is the
    // application icon. This is the best we can do on Wayland.
    // On X11, KWindowInfo could potentially get the window icon, but the KWin
    // scripting API doesn't expose the window ID needed for that.
    // The fallback to theme icon (via setWindowIconFromFile with empty iconPath)
    // will try to find an icon matching the resourceClass.

    m_dockedWindows[slotIndex]->item->setWindowIconFromFile(QString(), resourceClass);
}

/*
 * saveWindowIconToFile
 * Saves base64-encoded window icon to a temporary file and returns the path.
 * If base64 is empty or saving fails, returns empty string.
 */
QString DockerDaemon::saveWindowIconToFile(const QString &base64Data, int slotIndex, const QString &resourceClass)
{
    if (base64Data.isEmpty()) {
        WKDocker::Logging::logWarn(QStringLiteral("saveWindowIconToFile: base64 data is EMPTY for slot=%1, resourceClass=%2")
            .arg(slotIndex).arg(resourceClass));
        return QString();
    }

    WKDocker::Logging::logInfo(QStringLiteral("saveWindowIconToFile: slot=%1, resourceClass=%2, base64 length=%3")
        .arg(slotIndex).arg(resourceClass).arg(base64Data.length()));

    QString tempDir = QDir::tempPath() + "/wkdocker/icons";
    if (!QDir().mkpath(tempDir)) {
        WKDocker::Logging::logWarn(QStringLiteral("saveWindowIconToFile: failed to create temp dir"));
        return QString();
    }

    QString fileName = tempDir + QString("/icon_%1_%2.png").arg(slotIndex).arg(QDateTime::currentMSecsSinceEpoch());

    QByteArray imageData = QByteArray::fromBase64(base64Data.toLatin1());
    WKDocker::Logging::logInfo(QStringLiteral("saveWindowIconToFile: decoded data size=%1 bytes").arg(imageData.size()));

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        WKDocker::Logging::logWarn(QStringLiteral("saveWindowIconToFile: failed to open file for writing: %1").arg(fileName));
        return QString();
    }
    file.write(imageData);
    file.close();
    WKDocker::Logging::logInfo(QStringLiteral("saveWindowIconToFile: successfully saved to %1").arg(fileName));

    return fileName;
}

// Handle an updateConfiguration call from the kwin script
void DockerDaemon::updateConfiguration(int slotIndex)
{
    const CommandStruct c = {slotIndex, SetupAvailable};
    m_commandQueue.enqueue(c);
    invokeShortcut();
}

// Handle a requestCommand from the kwin script.
void DockerDaemon::requestCommand(int &slotIndex, int &command) {
    if (!m_commandQueue.isEmpty()) {
        struct CommandStruct commandStruct = m_commandQueue.dequeue();
        slotIndex = commandStruct.slotIndex;
        command = commandStruct.command;
    } else {
        // deterministically return -1,-1 to indicate empty
        slotIndex = -1;
        command = -1;
    }
};

// Handle a request for setup configuration from the kwin script
void DockerDaemon::requestSetup(int slotIndexIn,
                                int &slotIndexOut,
                                bool &skipPager,
                                bool &skipTaskbar,
                                bool &iconifyIfMinimized,
                                bool &lockToDeskTop,
                                bool &sticky)
{
    slotIndexOut = slotIndexIn;
    if (slotIndexIn < 0 || slotIndexIn >= NUM_SLOTS || m_dockedWindows[slotIndexIn] == nullptr) {
        // default values
        skipPager = false;
        skipTaskbar = false;
        iconifyIfMinimized = DEFAULT_IconifyIfMinimized;
        lockToDeskTop = DEFAULT_LockToDesktop;
        sticky = DEFAULT_Sticky;
        return;
    }

    ConfigSettings *currentConfig = m_dockedWindows[slotIndexIn]->config;

    currentConfig->getConfigItem(SKIP_PAGER_KEY, skipPager);
    currentConfig->getConfigItem(SKIP_TASKBAR_KEY, skipTaskbar);
    currentConfig->getConfigItem(ICONIFY_IF_MINIMIZED_KEY, iconifyIfMinimized);
    currentConfig->getConfigItem(LOCK_TO_DESKTOP_KEY, lockToDeskTop);
    currentConfig->getConfigItem(STICKY_KEY, sticky);
}

void DockerDaemon::requestGlobalSettings(QString &pickShortcut)
{
    // Return globally stored pick shortcut if available. Default to Meta+Shift+P
    QString val = ConfigSettings::getPickShortcut();
    pickShortcut = val;
}

void DockerDaemon::shouldAutoDock(const QString &appKey, const QString &caption, bool &enabled)
{
    // First check runtime docked windows (in case daemon is running with docked windows)
    int runtimeMatchCount = 0;
    bool runtimeCaptionMatches = false;
    
    for (int i = 0; i < NUM_SLOTS; ++i) {
        if (m_dockedWindows[i] != nullptr) {
            ConfigSettings *cfg = m_dockedWindows[i]->config;
            QString storedCaption;
            cfg->getConfigItem(DOCKED_CAPTION_KEY, storedCaption);
            bool autoDockEnabled = false;
            cfg->getConfigItem(AUTODOCK_KEY, autoDockEnabled);
            
            if (autoDockEnabled) {
                runtimeMatchCount++;
                if (storedCaption == caption) {
                    runtimeCaptionMatches = true;
                }
            }
        }
    }
    
    // If runtime has matching docked window, use that result
    if (runtimeMatchCount > 0) {
        if (runtimeMatchCount > 1 && !runtimeCaptionMatches) {
            enabled = false;
            qWarning() << "WKDocker: Multiple windows from" << appKey << "are docked, cannot auto-dock ambiguous window:" << caption;
        } else if ((runtimeMatchCount == 1 && runtimeCaptionMatches) || (runtimeMatchCount > 0 && runtimeCaptionMatches)) {
            enabled = true;
        } else {
            enabled = false;
        }
        return;
    }
    
    // No runtime matches - check persisted config for this appKey
    m_configFile.beginGroup(appKey);
    bool autoDockEnabled = m_configFile.value(AUTODOCK_KEY, false).toBool();
    QString storedCaption = m_configFile.value(DOCKED_CAPTION_KEY, QString()).toString();
    m_configFile.endGroup();
    
    if (autoDockEnabled && storedCaption == caption) {
        enabled = true;
    } else {
        enabled = false;
    }
}

void DockerDaemon::setConfigFile(const QSettings &settings)
{
    // Store provided settings info and reopen internal settings from same file
    m_configFileName = settings.fileName();
    m_configFileFormat = settings.format();
    // QSettings is non-copyable. Reconstruct the member in-place to point at the
    // requested backend/file so subsequent reads use the same file as the test.
    m_configFile.~QSettings();
    new (&m_configFile) QSettings(m_configFileName, m_configFileFormat);
}

void DockerDaemon::setGlobalPickShortcut(const QString &pickShortcut)
{
    m_configFile.setValue("Global/PickShortcut", pickShortcut);
}

// Possible future enhancement - In case we need to keep track for some reason in the future
void DockerDaemon::onManualMinimizeChange(int slotIndex, bool minimized)
{
}

/*
 * onClientClosed
 * Shut down and delete artifacts for a window when the user
 * closes it
 */
void DockerDaemon::onClientClosed(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= NUM_SLOTS) {
        qWarning() << "onClientClosed: invalid slot index" << slotIndex;
        return;
    }

    DockedWindow *currentWindow = m_dockedWindows[slotIndex];

    if (currentWindow == nullptr)
        return;
    // Remove any pending commands referring to this slot
    QQueue<CommandStruct> filtered;
    while (!m_commandQueue.isEmpty()) {
        CommandStruct cs = m_commandQueue.dequeue();
        if (cs.slotIndex != slotIndex)
            filtered.enqueue(cs);
    }
    m_commandQueue = filtered;

    delete currentWindow->config;
    delete currentWindow->item;
    delete currentWindow;
    m_dockedWindows[slotIndex] = nullptr;
}

/*
 * onCaptionChanged
 * Notify the TrayItem instance when the caption (window title)
 * changes, so it can update the tooltip and possibly put up
 * a temporary notification window (if the 'Balloon on Title Changes'
 * flag is set.
 */
void DockerDaemon::onCaptionChanged(int slotIndex, QString newTitle)
{
    if (slotIndex < 0 || slotIndex >= NUM_SLOTS) return;
    if (m_dockedWindows[slotIndex] && m_dockedWindows[slotIndex]->item)
        m_dockedWindows[slotIndex]->item->changeWindowTitle(newTitle);
}

/*
 * toggleHideShow
 * Notify the kwin script to iconify or activate
 * the window (depending on whether it is currently
 * active or not.
 */
void DockerDaemon::toggleHideShow(int slotIndex)
{
    m_commandQueue.enqueue( {slotIndex, ToggleWindowState});
    invokeShortcut();
}

/*
 * doUndock
 * Clean up config data, remove the TrayItem instance, and
 * notify the kwin script when the user requests that the
 * window be undocked.
 */
void DockerDaemon::doUndock(int slotIndex)
{
    DockedWindow *currentWindow = m_dockedWindows[slotIndex];
    if (currentWindow != nullptr) {
        m_commandQueue.enqueue( {slotIndex, UndockWindow});
        invokeShortcut();

        // Before removing, clear the AutoDockOnLaunch flag so future launches are not auto-docked
        currentWindow->config->setConfigItem(AUTODOCK_KEY, false);
        currentWindow->config->saveSettingsApp();

        delete currentWindow->config;
        delete currentWindow->item;
        delete currentWindow;
        m_dockedWindows[slotIndex] = nullptr;
    }
}

void DockerDaemon::doUndockAll()
{
    for (int i = 0; i < NUM_SLOTS; ++i) {
        if (m_dockedWindows[i] != nullptr) {
            doUndock(i);
        }
    }
}

/*
 * closeWindow
 * Notify the kwin script that the user wants
 * to close the window.
 */
void DockerDaemon::closeWindow(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= NUM_SLOTS) {
        qWarning() << "closeWindow: invalid slot index" << slotIndex;
        return;
    }
    m_commandQueue.enqueue({slotIndex, CloseWindow});
    invokeShortcut();
}

void DockerDaemon::about()
{
    QMessageBox aboutBox;

    aboutBox.setIconPixmap(QIcon::fromTheme("view-conceal").pixmap(64, 64));
    aboutBox.setWindowTitle(tr("About %1 - %2").arg(qApp->applicationName()).arg(qApp->applicationVersion()));
    aboutBox.setText(Constants::ABOUT_MESSAGE);
    aboutBox.setInformativeText(tr("See %1 for more information.").arg(Constants::WEBSITE));

    aboutBox.setStandardButtons(QMessageBox::Ok);
    aboutBox.exec();
}

void DockerDaemon::showError(const QString &title, const QString &message)
{
    QMessageBox::critical(0, title, message);
}

void DockerDaemon::invokeShortcut()
{
    if (m_shortcutInvoker && m_shortcutInvoker->isValid()) {
        m_shortcutInvoker->invokeShortcut(QStringLiteral("dockerCommandAvailable"));
        // reset retry state
        if (m_shortcutRetryTimer->isActive()) {
            m_shortcutRetryTimer->stop();
            m_shortcutRetryCount = 0;
        }
        return;
    }

    // If invoker isn't valid right now, start retrying for a short period.
    if (!m_shortcutRetryTimer->isActive()) {
        m_shortcutRetryCount = 0;
        m_shortcutRetryTimer->start();
    }
}

void DockerDaemon::tryInvokeShortcutRetry()
{
    if (m_shortcutInvoker && m_shortcutInvoker->isValid()) {
        m_shortcutInvoker->invokeShortcut(QStringLiteral("dockerCommandAvailable"));
        m_shortcutRetryTimer->stop();
        m_shortcutRetryCount = 0;
        return;
    }

    ++m_shortcutRetryCount;
    if (m_shortcutRetryCount >= MAX_SHORTCUT_RETRIES) {
        // Give up for now; leave queue intact so script can poll later
        m_shortcutRetryTimer->stop();
        m_shortcutRetryCount = 0;
        qWarning() << "DockerDaemon::invokeShortcut: giving up after retries";
    }
}

/*
 * settingsChanged
 * Called from KCModule via D-Bus when user changes settings in System Settings.
 * This allows real-time updates without restarting the daemon.
 */
void DockerDaemon::settingsChanged(bool loggingEnabled, const QString &pickShortcut)
{
    // Only update logging state if actually changed
    bool currentLoggingEnabled = WKDocker::Logging::isLoggingEnabled();
    if (loggingEnabled != currentLoggingEnabled) {
        WKDocker::Logging::setLoggingEnabled(loggingEnabled);
        WKDocker::Logging::logInfo(QStringLiteral("Logging enabled changed to: %1").arg(loggingEnabled));
    }

    // Update pick shortcut only if changed
    QString currentShortcut = ConfigSettings::getPickShortcut();
    if (!pickShortcut.isEmpty() && pickShortcut != currentShortcut) {
        ConfigSettings::setPickShortcut(pickShortcut);
        WKDocker::Logging::logInfo(QStringLiteral("Pick shortcut updated to: %1").arg(pickShortcut));
    }

    // Broadcast to all TrayItems that global settings changed
    for (int i = 0; i < NUM_SLOTS; ++i) {
        if (m_dockedWindows[i] != nullptr) {
            updateConfiguration(i);
        }
    }
}
