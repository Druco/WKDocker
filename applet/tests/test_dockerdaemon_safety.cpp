#include <QtTest>
#include "../dockerdaemon.h"

class TestDockerDaemonSafety : public QObject
{
    Q_OBJECT
private slots:
    void testRequestSetupInvalidSlot();
};

void TestDockerDaemonSafety::testRequestSetupInvalidSlot()
{
    DockerDaemon d;
    int out;
    bool a,b,c,e,f;
    d.requestSetup(-1, out, a, b, c, e, f);
    QCOMPARE(out, -1);
}

QTEST_MAIN(TestDockerDaemonSafety)
#include "test_dockerdaemon_safety.moc"
