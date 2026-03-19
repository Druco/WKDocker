/*
 *  Copyright (C) 2025 Bruce Anderson <bcom@andtru.org>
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

#include "defaultshortcutinvoker.h"
#include "defaulttrayitemfactory.h"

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
        m_dockedWindows[i] = NULL;
    }

    // register DBus object at org.kde.myapp/foobar
    bool ok = QDBusConnection::sessionBus().registerService("org.andtru.wkdocker");
    if (ok) {
        ok = QDBusConnection::sessionBus().registerObject("/docker", this, QDBusConnection::ExportScriptableContents);
    }
    m_registeredDbus = ok;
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

    m_dockedWindows[slotIndex] = currentWindow;
    connect(currentWindow->item, SIGNAL(about()), this, SLOT(about()));
    connect(currentWindow->item, SIGNAL(updateConfiguration(int)), this, SLOT(updateConfiguration(int)));
    connect(currentWindow->item, SIGNAL(closeWindow(int)), this, SLOT(closeWindow(int)));
    connect(currentWindow->item, SIGNAL(doUndockAll()), this, SLOT(doUndockAll()));
    connect(currentWindow->item, SIGNAL(doUndock(int)), this, SLOT(doUndock(int)));
    connect(currentWindow->item, SIGNAL(toggleHideShow(int)), this, SLOT(toggleHideShow(int)));

    updateConfiguration(slotIndex);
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
    QString val = m_configFile.value("Global/PickShortcut", "Meta+Shift+P").toString();
    pickShortcut = val;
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
    DockedWindow *currentWindow = m_dockedWindows[slotIndex];

    if (currentWindow == NULL)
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
    m_dockedWindows[slotIndex] = NULL;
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
    if (currentWindow != NULL) {
        m_commandQueue.enqueue( {slotIndex, UndockWindow});
        invokeShortcut();

        delete currentWindow->config;
        delete currentWindow->item;
        delete currentWindow;
        m_dockedWindows[slotIndex] = NULL;
    }
}

void DockerDaemon::doUndockAll()
{
    for (int i = 0; i < NUM_SLOTS; ++i) {
        if (m_dockedWindows[i] != NULL) {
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
    m_commandQueue.enqueue({slotIndex, CloseWindow});
    invokeShortcut();
}

void DockerDaemon::about()
{
    QMessageBox aboutBox;

    aboutBox.setIconPixmap(QPixmap(":/images/kdocker.png"));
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
    }
}
