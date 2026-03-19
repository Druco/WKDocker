#include <QtTest>
#include <QSignalSpy>
#include <QMenu>
#include <QAction>
#include <QSettings>
#include <QString>

#include "../configsettings.h"
#include "../trayitem.h"
#include "test_helpers.h"

class TestTrayItemOptions : public QObject
{
    Q_OBJECT

private slots:
    void testSkipTaskbarActionUpdatesConfig();
    void testUndockAllActionEmitsSignal();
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

QTEST_MAIN(TestTrayItemOptions)
#include "test_trayitem_options.moc"
