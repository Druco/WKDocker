#include <QtTest>
#include <QAction>
#include <QSignalSpy>
#include <QSettings>
#include <QString>

#include "../configsettings.h"
#include "../trayitem.h"
#include "test_helpers.h"

class TestTrayItemToggleActions : public QObject
{
    Q_OBJECT

private slots:
    void testToggleOptionsUpdateConfig();
};

void TestTrayItemToggleActions::testToggleOptionsUpdateConfig()
{
    QSettings settings;
    ConfigSettings cfg(settings, "app");
    TrayItem tray(0, "app", "title", &cfg);

    QSignalSpy spy(&tray, SIGNAL(updateConfiguration(int)));

    struct OptionCheck {
        const char *label;
        const char *key;
    } checks[] = {
        {"Skip pager", SKIP_PAGER_KEY},
        {"Sticky", STICKY_KEY},
    };

    for (const OptionCheck &check : checks) {
        QAction *action = TestHelpers::findActionRecursive(tray.contextMenu(), QString::fromUtf8(check.label));
        QVERIFY(action);

        int before = spy.count();
        action->trigger();
        QCOMPARE(spy.count(), before + 1);
        bool value = false;
        cfg.getConfigItem(check.key, value);
        QCOMPARE(value, true);

        action->trigger();
        QCOMPARE(spy.count(), before + 2);
        cfg.getConfigItem(check.key, value);
        QCOMPARE(value, false);
    }
}

QTEST_MAIN(TestTrayItemToggleActions)
#include "test_trayitem_toggle_actions.moc"
