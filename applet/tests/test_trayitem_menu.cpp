#include <QtTest>
#include "../trayitem.h"

class TestTrayItemMenu : public QObject
{
    Q_OBJECT
private slots:
    void testMenuActionsExist();
};

void TestTrayItemMenu::testMenuActionsExist()
{
    QSettings s;
    ConfigSettings cfg(s, "app");
    TrayItem t(0, "app", "title", &cfg);
    QVERIFY(t.contextMenu() != nullptr);
}

QTEST_MAIN(TestTrayItemMenu)
#include "test_trayitem_menu.moc"
