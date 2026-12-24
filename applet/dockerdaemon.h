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

#ifndef DOCKERDAEMON_H
#define DOCKERDAEMON_H

#include "constants.h"
#include "trayitem.h"
#include "configsettings.h"

#include <QObject>
#include <QSettings>
#include <QQueue>
#include <QString>

class TrayItem;  // Forward reference

struct DockedWindow
{
    TrayItem *item;
    ConfigSettings *config;
};

class DockerDaemon : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.andtru.wkdocker.DockerDaemon")

public:
    explicit DockerDaemon(QObject *parent = nullptr);
    ~DockerDaemon();

    // Registers the D-Bus service. Returns false if another instance owns it.
    bool registerOnBus();

    Q_SCRIPTABLE void addNewWindow(int slotIndex, const QString &windowName,
                                   const QString &windowTitle, const QString &desktopFileName);
    Q_SCRIPTABLE void requestSetup(int slotIndexIn,
                                   int &slotIndexOut,
                                   bool &skipPager,
                                   bool &skipTaskbar,
                                   bool &iconifyIfMinimized,
                                   bool &lockToDeskTop,
                                   bool &sticky);

    Q_SCRIPTABLE void onClientClosed(int slotIndex);
    Q_SCRIPTABLE void onCaptionChanged(int slotIndex, const QString &newTitle);
    Q_SCRIPTABLE void requestCommand(int &slotIndex, int &command, int &pending);

public slots:
    void about();
    void updateConfiguration(int slotIndex);
    void closeWindow(int slotIndex);
    void doUndockAll();
    void doUndock(int slotIndex);
    void toggleHideShow(int slotIndex);

private:
    /* The values in this enum must match the constants defined
       in the 'main.js' file of the kwin script.
    */
    enum Command {
        NoCommand = 0,
        ToggleWindowState = 4001,
        UndockWindow,
        UndockAll,
        CloseWindow,
        SetupAvailable
    };

    struct CommandStruct
    {
        int slotIndex;
        Command command;
    };

    bool validSlot(int slotIndex) const;
    void sendCommand(int slotIndex, Command command);
    void removeSlot(int slotIndex);

    QSettings m_configFile;
    DockedWindow *m_dockedWindows[NUM_SLOTS] = {};
    QQueue<CommandStruct> m_commandQueue;
};
#endif // DOCKERDAEMON_H
