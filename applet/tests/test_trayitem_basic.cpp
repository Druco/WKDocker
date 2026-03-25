#include <QtTest>
#include "../trayitem.h"

class TestTrayItemBasic : public QObject
{
    Q_OBJECT
private slots:
    void testChangeTitleUpdatesTooltip();
};

void TestTrayItemBasic::testChangeTitleUpdatesTooltip()
{
    QSettings s;
    ConfigSettings cfg(s, "app");
    TrayItem t(0, "app", "title", &cfg);
    t.changeWindowTitle("newtitle");
    QCOMPARE(t.toolTip().contains("newtitle"), true);
}

QTEST_MAIN(TestTrayItemBasic)
#include "test_trayitem_basic.moc"
