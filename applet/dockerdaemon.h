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

#ifndef DOCKERDAEMON_H
#define DOCKERDAEMON_H

#include "constants.h"
#include "trayitem.h"
#include "configsettings.h"
#include "shortcutinvoker.h"
#include "trayitemfactory.h"

#include <QObject>
#include <QtDBus/QDBusConnection>
#include <QSettings>
#include <QMainWindow>
#include <QWidget>
#include <QQueue>
#include <QString>
#include <memory>
#include <QTimer>

class TrayItem;  // Forward reference

struct DockedWindow
{
    TrayItem *item;
    ConfigSettings *config;
};

// Interfaces live in their own headers now

class DockerDaemon : public QObject
{
    Q_OBJECT

public:
    DockerDaemon(QWidget *parent = nullptr,
                 std::unique_ptr<TrayItemFactoryInterface> trayFactory = nullptr,
                 std::unique_ptr<ShortcutInvokerInterface> shortcutInvoker = nullptr);
    ~DockerDaemon();

    Q_SCRIPTABLE virtual void addNewWindow(int slotIndex, QString windowName, QString windowTitle);
    Q_SCRIPTABLE void setWindowIcon(int slotIndex, QString iconBase64);
    Q_SCRIPTABLE void setWindowIconFromWindow(int slotIndex, const QString &resourceClass);
    QString saveWindowIconToFile(const QString &base64Data, int slotIndex, const QString &resourceClass);
    Q_SCRIPTABLE void requestSetup(int slotIndexIn,
                                  int &slotIndexOut,
                                  bool &skipPager,
                                  bool &skipTaskbar,
                                  bool &iconifyIfMinimized,
                                  bool &lockToDeskTop,
                                  bool &sticky);
    Q_SCRIPTABLE void requestGlobalSettings(QString &pickShortcut);
    Q_SCRIPTABLE void setGlobalPickShortcut(const QString &pickShortcut);
    Q_SCRIPTABLE void shouldAutoDock(const QString &appKey, const QString &caption, bool &enabled);
    // Test seam: allow injecting config for unit tests
    void setConfigFile(const QSettings &settings);

    Q_SCRIPTABLE void onManualMinimizeChange(int slotIndex, bool minimized);
    Q_SCRIPTABLE void onClientClosed(int slotIndex);
    Q_SCRIPTABLE void onCaptionChanged(int slotIndex, QString newTitle);
    Q_SCRIPTABLE void requestCommand(int &slotIndex, int &command);
    Q_SCRIPTABLE void settingsChanged(bool loggingEnabled, const QString &pickShortcut);


public slots:
    void about();
    void updateConfiguration(int slotIndex);
    void closeWindow(int slotIndex);
    void doUndockAll();
    void doUndock(int slotIndex);
    void toggleHideShow(int slotIndex);

private:
    QSettings m_configFile;
    QString m_configFileName;
    QSettings::Format m_configFileFormat;
    DockedWindow *m_dockedWindows[NUM_SLOTS];
    bool m_registeredDbus;
    std::unique_ptr<TrayItemFactoryInterface> m_trayItemFactory;
    std::unique_ptr<ShortcutInvokerInterface> m_shortcutInvoker;

protected:
    /* Test seams / overridable hooks */
    virtual void showError(const QString &title, const QString &message);
    virtual void invokeShortcut();

private slots:
    void tryInvokeShortcutRetry();

private:
    QTimer *m_shortcutRetryTimer{nullptr};
    int m_shortcutRetryCount{0};
    void cleanupOldTempIcons();
    static constexpr int MAX_SHORTCUT_RETRIES = 5;
    static constexpr int SHORTCUT_RETRY_INTERVAL_MS = 1000; // 1s

    /* The values in this enum must match the constants defined
       in the 'main.js' file of the kwin script.
    */
    enum Command {
        ToggleWindowState = 4001,
        UndockWindow,
        UndockAll,
        CloseWindow,
        SetupAvailable,
        RescanWindows
    };

    struct CommandStruct
    {
        int slotIndex;
        Command command;
    };

    QQueue<CommandStruct> m_commandQueue;
};
#endif // DOCKERDAEMON_H
