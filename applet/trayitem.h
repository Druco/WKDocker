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
#include <QTimer>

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
    TrayItem(int slotNumber, QString windowName, QString windowTitle, ConfigSettings *configFile, bool createGui = true);
    ~TrayItem();

    void changeWindowTitle(QString newTitle);

public slots:
    void setCustomIcon(QString path);
    void setWindowIconFromFile(QString iconPath, QString resourceClass);
    void resetIcon();
    void selectCustomIcon(bool value);
    void setSkipTaskbar(bool value);
    void setSkipPager(bool value);
    void setSticky(bool value);
    void setIconifyMinimized(bool value);
    void setLockToDesktop(bool value);
    void setBalloonOnTitleChange(bool value);

private slots:
    void toggleWindow();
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
    int  nonZeroBalloonTimeout();
    TrayItemConfig readConfigGlobals();

    void updateTitle();
    void createContextMenu();

    bool m_customIcon;
    QString m_windowIconPath;

    DockerDaemon *m_parent;
    int m_slotIndex;
    ConfigSettings *m_configFile;
    TrayItemSettings m_settings;

    long m_desktop;
    QString m_dockedAppName;
    QString m_windowTitle;

    QMenu *m_contextMenu = nullptr;
    QMenu *m_optionsMenu = nullptr;
    QAction *m_actionSetIcon = nullptr;
    QAction *m_actionSkipTaskbar = nullptr;
    QAction *m_actionSkipPager = nullptr;
    QAction *m_actionSticky = nullptr;
    QAction *m_actionIconifyMinimized = nullptr;
    QAction *m_actionLockToDesktop = nullptr;
    QAction *m_actionBalloonOnTitleChange = nullptr;
    QAction *m_actionToggle = nullptr;
    QAction *m_actionSetPickShortcut = nullptr;
    QMenu *m_defaultsMenu = nullptr;
    QAction *m_actionSaveSettingsApp = nullptr;
    QAction *m_actionSaveSettingsGlobal = nullptr;
    QTimer *m_showRetryTimer = nullptr;
    int m_showRetryCount = 0;
    static constexpr int MAX_TRAY_SHOW_RETRIES = 5;
    static constexpr int TRAY_SHOW_RETRY_INTERVAL_MS = 1000; // 1s
};

#endif	/* TRAYITEM_H */
