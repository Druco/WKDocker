#include <QtTest>
#include <QSignalSpy>
#include <QMenu>
#include <QAction>
#include <QSettings>
#include <QString>
#include <QTemporaryDir>

#include "../configsettings.h"
#include "../trayitem.h"
#include "test_helpers.h"

class TestTrayItemOptions : public QObject
{
    Q_OBJECT

private slots:
    void testSkipTaskbarActionUpdatesConfig();
    void testUndockAllActionEmitsSignal();
    void testAutoDockActionExistsInOptions();
    void testAutoDockTogglePersistsImmediately();
};

void TestTrayItemOptions::testSkipTaskbarActionUpdatesConfig()
{
    QSettings settings;
    ConfigSettings cfg(settings, "app");
    TrayItem tray(0, "app", "title", &cfg);

    QSignalSpy spy(&tray, SIGNAL(updateConfiguration(int)));

    QAction *action = TestHelpers::findActionRecursive(tray.contextMenu(), QStringLiteral("Skip taskbar"));
    QVERIFY(action);
    action->trigger();

    bool skipTaskbar = false;
    cfg.getConfigItem(SKIP_TASKBAR_KEY, skipTaskbar);
    QCOMPARE(skipTaskbar, true);
    QCOMPARE(spy.count(), 1);
}

void TestTrayItemOptions::testUndockAllActionEmitsSignal()
{
    QSettings settings;
    ConfigSettings cfg(settings, "app");
    TrayItem tray(0, "app", "title", &cfg);

    QSignalSpy spy(&tray, SIGNAL(doUndockAll()));

    QAction *action = TestHelpers::findActionRecursive(tray.contextMenu(), QStringLiteral("Undock All"));
    QVERIFY(action);
    action->trigger();
    QCOMPARE(spy.count(), 1);
}

void TestTrayItemOptions::testAutoDockActionExistsInOptions()
{
    QSettings settings;
    ConfigSettings cfg(settings, "app");
    TrayItem tray(0, "app", "title", &cfg);

    QMenu *contextMenu = tray.contextMenu();
    QVERIFY(contextMenu);

    QAction *optionsAction = nullptr;
    for (QAction *action : contextMenu->actions()) {
        if (action->text() == QStringLiteral("Options")) {
            optionsAction = action;
            break;
        }
    }
    QVERIFY(optionsAction);

    QMenu *optionsMenu = optionsAction->menu();
    QVERIFY(optionsMenu);

    QAction *autoDockAction = nullptr;
    for (QAction *action : optionsMenu->actions()) {
        if (action->text() == QStringLiteral("Auto dock on launch")) {
            autoDockAction = action;
            break;
        }
    }
    QVERIFY(autoDockAction);
    QVERIFY(autoDockAction->isCheckable());
}

void TestTrayItemOptions::testAutoDockTogglePersistsImmediately()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test_autodock_toggle.ini";
    QSettings settings(file, QSettings::IniFormat);

    // Start with AutoDockOnLaunch = false (default)
    ConfigSettings cfg(settings, "MyApp");
    cfg.saveSettingsApp();

    // Verify initial state is false
    QSettings check1(file, QSettings::IniFormat);
    bool initial = check1.value("MyApp/" AUTODOCK_KEY, false).toBool();
    QVERIFY(initial == false);

    // Create TrayItem with the config
    TrayItem tray(0, "MyApp", "MyTitle", &cfg);

    // Find and toggle the Auto dock on launch action
    QMenu *contextMenu = tray.contextMenu();
    QAction *optionsAction = nullptr;
    for (QAction *action : contextMenu->actions()) {
        if (action->text() == QStringLiteral("Options")) {
            optionsAction = action;
            break;
        }
    }
    QVERIFY(optionsAction);

    QMenu *optionsMenu = optionsAction->menu();
    QVERIFY(optionsMenu);

    QAction *autoDockAction = nullptr;
    for (QAction *action : optionsMenu->actions()) {
        if (action->text() == QStringLiteral("Auto dock on launch")) {
            autoDockAction = action;
            break;
        }
    }
    QVERIFY(autoDockAction);

    // Ensure it's unchecked first, then toggle on via trigger() which simulates user click
    autoDockAction->setChecked(false);
    autoDockAction->trigger();

    // Verify file now contains AutoDockOnLaunch=true WITHOUT calling saveSettingsApp explicitly
    QSettings check2(file, QSettings::IniFormat);
    bool saved = check2.value("MyApp/" AUTODOCK_KEY, false).toBool();
    QVERIFY2(saved == true, "AutoDockOnLaunch should be persisted immediately without Save settings menu");
}

QTEST_MAIN(TestTrayItemOptions)
#include "test_trayitem_options.moc"
