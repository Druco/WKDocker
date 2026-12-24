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

#include <QApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QMessageBox>
#include <QPixmap>

static const char *SERVICE_NAME = "org.andtru.wkdocker";
static const char *OBJECT_PATH  = "/docker";

DockerDaemon::DockerDaemon(QObject *parent)
    : QObject(parent)
{
}

DockerDaemon::~DockerDaemon()
{
    for (int i = 0; i < NUM_SLOTS; ++i) {
        if (m_dockedWindows[i]) {
            delete m_dockedWindows[i]->item;
            delete m_dockedWindows[i]->config;
            delete m_dockedWindows[i];
        }
    }
    QDBusConnection::sessionBus().unregisterObject(OBJECT_PATH);
    QDBusConnection::sessionBus().unregisterService(SERVICE_NAME);
}

bool DockerDaemon::registerOnBus()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning("Cannot connect to the D-Bus session bus.");
        return false;
    }
    if (!bus.registerObject(OBJECT_PATH, this, QDBusConnection::ExportScriptableContents)) {
        qWarning("Cannot register D-Bus object %s", OBJECT_PATH);
        return false;
    }
    if (!bus.registerService(SERVICE_NAME)) {
        qWarning("Cannot register D-Bus service %s (already running?)", SERVICE_NAME);
        return false;
    }
    return true;
}

bool DockerDaemon::validSlot(int slotIndex) const
{
    return slotIndex >= 0 && slotIndex < NUM_SLOTS && m_dockedWindows[slotIndex] != nullptr;
}

/*
 * Queue a command for the kwin script and poke it via its keyless
 * global shortcut. The call is asynchronous so the tray UI never
 * blocks waiting on kglobalaccel/KWin.
 */
void DockerDaemon::sendCommand(int slotIndex, Command command)
{
    m_commandQueue.enqueue({slotIndex, command});

    QDBusMessage msg = QDBusMessage::createMethodCall("org.kde.kglobalaccel",
                                                      "/component/kwin",
                                                      "org.kde.kglobalaccel.Component",
                                                      "invokeShortcut");
    msg << QStringLiteral("dockerCommandAvailable");
    QDBusConnection::sessionBus().asyncCall(msg);
}

/*
 * Delete the tray item and config for a slot. deleteLater() is used
 * because this is often reached from a signal emitted by the TrayItem
 * itself (e.g. its context menu), and deleting it synchronously there
 * is a use-after-free.
 */
void DockerDaemon::removeSlot(int slotIndex)
{
    if (!validSlot(slotIndex))
        return;
    DockedWindow *w = m_dockedWindows[slotIndex];
    m_dockedWindows[slotIndex] = nullptr;

    w->item->disconnect(this);
    w->item->hide();
    w->item->deleteLater();
    w->config->deleteLater();
    delete w;
}

/*
 * addNewWindow
 * In response to a DBus call from the kwin script, setup the applet configuration
 * from saved configuration file and/or system defaults and spawn an instance of
 * TrayItem to provide the SystemTray icon and user I/O. Then update the configuration
 * to the kwin script so it knows how to react.
 */
void DockerDaemon::addNewWindow(int slotIndex, const QString &windowName,
                                const QString &windowTitle, const QString &desktopFileName)
{
    if (slotIndex == ALREADY_DOCKED) {
        QMessageBox::warning(nullptr, qApp->applicationName(), tr("Window already docked"));
        return;
    } else if (slotIndex == SLOTS_FULL) {
        QMessageBox::warning(nullptr, qApp->applicationName(),
                             tr("Maximum number of windows (%1) already docked").arg(NUM_SLOTS));
        return;
    } else if (slotIndex == NOT_NORMAL_WINDOW) {
        QMessageBox::warning(nullptr, qApp->applicationName(), tr("Selected window isn't a normal window"));
        return;
    } else if (slotIndex < 0 || slotIndex >= NUM_SLOTS) {
        return;
    }

    // Stale entry (e.g. a close notification was lost): replace it
    removeSlot(slotIndex);

    DockedWindow *currentWindow = new DockedWindow;
    currentWindow->config = new ConfigSettings(m_configFile, windowName);
    currentWindow->item = new TrayItem(slotIndex, windowName, windowTitle, desktopFileName,
                                       currentWindow->config);
    m_dockedWindows[slotIndex] = currentWindow;

    TrayItem *item = currentWindow->item;
    connect(item, &TrayItem::about, this, &DockerDaemon::about);
    connect(item, &TrayItem::updateConfiguration, this, &DockerDaemon::updateConfiguration);
    connect(item, qOverload<int>(&TrayItem::closeWindow), this, &DockerDaemon::closeWindow);
    connect(item, &TrayItem::doUndockAll, this, &DockerDaemon::doUndockAll);
    connect(item, qOverload<int>(&TrayItem::doUndock), this, &DockerDaemon::doUndock);
    connect(item, &TrayItem::toggleHideShow, this, &DockerDaemon::toggleHideShow);

    updateConfiguration(slotIndex);
}

// Tell the kwin script that new settings are available for a slot
void DockerDaemon::updateConfiguration(int slotIndex)
{
    if (validSlot(slotIndex))
        sendCommand(slotIndex, SetupAvailable);
}

// Handle a requestCommand from the kwin script.
void DockerDaemon::requestCommand(int &slotIndex, int &command, int &pending)
{
    if (m_commandQueue.isEmpty()) {
        slotIndex = -1;
        command = NoCommand;
    } else {
        const CommandStruct c = m_commandQueue.dequeue();
        slotIndex = c.slotIndex;
        command = c.command;
    }
    pending = m_commandQueue.size();
}

// Handle a request for setup configuration from the kwin script
void DockerDaemon::requestSetup(int slotIndexIn,
                                int &slotIndexOut,
                                bool &skipPager,
                                bool &skipTaskbar,
                                bool &iconifyIfMinimized,
                                bool &lockToDeskTop,
                                bool &sticky)
{
    skipPager = DEFAULT_SkipPager;
    skipTaskbar = DEFAULT_SkipTaskbar;
    iconifyIfMinimized = DEFAULT_IconifyIfMinimized;
    lockToDeskTop = DEFAULT_LockToDesktop;
    sticky = DEFAULT_Sticky;

    if (!validSlot(slotIndexIn)) {
        slotIndexOut = -1;   // script ignores invalid slots
        return;
    }
    slotIndexOut = slotIndexIn;
    ConfigSettings *currentConfig = m_dockedWindows[slotIndexIn]->config;

    currentConfig->getConfigItem(SKIP_PAGER_KEY, skipPager);
    currentConfig->getConfigItem(SKIP_TASKBAR_KEY, skipTaskbar);
    currentConfig->getConfigItem(ICONIFY_IF_MINIMIZED_KEY, iconifyIfMinimized);
    currentConfig->getConfigItem(LOCK_TO_DESKTOP_KEY, lockToDeskTop);
    currentConfig->getConfigItem(STICKY_KEY, sticky);
}

// The user closed a docked window: drop its tray icon.
void DockerDaemon::onClientClosed(int slotIndex)
{
    removeSlot(slotIndex);
}

/*
 * onCaptionChanged
 * Notify the TrayItem instance when the caption (window title)
 * changes, so it can update the tooltip and possibly show a
 * notification (if 'Balloon on title changes' is set).
 */
void DockerDaemon::onCaptionChanged(int slotIndex, const QString &newTitle)
{
    if (validSlot(slotIndex)) {
        m_dockedWindows[slotIndex]->item->changeWindowTitle(newTitle);
    } else if (slotIndex >= 0 && slotIndex < NUM_SLOTS) {
        // The script thinks this window is docked but we have no tray
        // icon for it (e.g. the daemon was restarted). Hand the window
        // back to the user instead of leaving it hidden with no icon.
        sendCommand(slotIndex, UndockWindow);
    }
}

void DockerDaemon::toggleHideShow(int slotIndex)
{
    if (validSlot(slotIndex))
        sendCommand(slotIndex, ToggleWindowState);
}

void DockerDaemon::doUndock(int slotIndex)
{
    if (validSlot(slotIndex)) {
        sendCommand(slotIndex, UndockWindow);
        removeSlot(slotIndex);
    }
}

void DockerDaemon::doUndockAll()
{
    for (int i = 0; i < NUM_SLOTS; i++) {
        doUndock(i);
    }
}

void DockerDaemon::closeWindow(int slotIndex)
{
    if (validSlot(slotIndex))
        sendCommand(slotIndex, CloseWindow);
}

void DockerDaemon::about()
{
    QMessageBox aboutBox;

    aboutBox.setIconPixmap(QPixmap(":/images/kdocker.png"));
    aboutBox.setWindowTitle(tr("About %1 - %2").arg(qApp->applicationName(), qApp->applicationVersion()));
    aboutBox.setText(Constants::ABOUT_MESSAGE);
    aboutBox.setInformativeText(tr("Based on KDocker: %1")
                                .arg("<a href=\"https://github.com/user-none/KDocker\">https://github.com/user-none/KDocker</a>"));
    aboutBox.setStandardButtons(QMessageBox::Ok);
    aboutBox.exec();
}
