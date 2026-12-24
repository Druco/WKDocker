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

#ifndef TRAYITEM_H
#define	TRAYITEM_H

#include "configsettings.h"
#include "dockerdaemon.h"

#include <QAction>
#include <QEvent>
#include <QIcon>
#include <QMenu>
#include <QObject>
#include <QString>
#include <QSystemTrayIcon>
#include <QSettings>

class DockerDaemon;

#define DEFAULT_CustomIcon        QString()
#define DEFAULT_BalloonTimeout    4000       // 4 seconds
#define DEFAULT_SkipTaskbar       false
#define DEFAULT_SkipPager         false
#define DEFAULT_Sticky            false
#define DEFAULT_IconifyMinimized  true
#define DEFAULT_LockToDesktop     true       // Restore to original desktop (default) else restore to active desktop

#define NOARG (int8_t)-1    // 'bool' in unset state


enum Option {
    SkipTaskbar,
    SkipPager,
    Sticky,
    IconifyMinimized,
    LockToDesktop,
    Option_MAX
};

struct TrayItemArgs    // from cmd line only
{
    QString sCustomIcon;
    int iBalloonTimeout;
    int8_t opt[Option_MAX];
};

typedef TrayItemArgs TrayItemConfig;

struct TrayItemSettings   // from 1) cmd line, 2) app config, 3) global config, 4) default
{
    QString sCustomIcon;
    int iBalloonTimeout;
    bool opt[Option_MAX];
};

class TrayItem : public QSystemTrayIcon
{
    Q_OBJECT

public:
    TrayItem(int slotNumber, const QString &windowName, const QString &windowTitle,
             const QString &desktopFileName, ConfigSettings *configFile);
    ~TrayItem();

    void changeWindowTitle(QString newTitle);

public slots:
    void setCustomIcon(QString path);
    void selectCustomIcon(bool value);
    void setSkipTaskbar(bool value);
    void setSkipPager(bool value);
    void setSticky(bool value);
    void setIconifyMinimized(bool value);
    void setLockToDesktop(bool value);
    void setBalloonOnTitleChange(bool value);

private slots:
    void onActivated(QSystemTrayIcon::ActivationReason reason);
    void doUndock();
    void saveSettingsGlobal();
    void saveSettingsApp();
    void closeWindow();

signals:
    void doUndock(int);
    void toggleHideShow(int);
    void doUndockAll();
    void about();
    void updateConfiguration(int);
    void closeWindow(int);

private:
    void updateTitle();
    void showBalloonIfEnabled();
    QIcon applicationIcon() const;
    void createContextMenu();

    int m_slotIndex;
    ConfigSettings *m_configFile;
    TrayItemSettings m_settings;

    QString m_dockedAppName;
    QString m_desktopFileName;
    QString m_windowTitle;

    QMenu *m_contextMenu;
    QMenu *m_optionsMenu;
    QAction *m_actionSetIcon;
    QAction *m_actionSkipTaskbar;
    QAction *m_actionSkipPager;
    QAction *m_actionSticky;
    QAction *m_actionIconifyMinimized;
    QAction *m_actionLockToDesktop;
    QAction *m_actionBalloonOnTitleChange;
    QAction *m_actionToggle;
    QMenu *m_defaultsMenu;
    QAction *m_actionSaveSettingsApp;
    QAction *m_actionSaveSettingsGlobal;
};

#endif	/* TRAYITEM_H */

