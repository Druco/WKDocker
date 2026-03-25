#include <QtTest>
#include "../dockerdaemon.h"

class TestDockerDaemonLifecycle : public QObject
{
    Q_OBJECT
private slots:
    void testAddAndClose();
};

void TestDockerDaemonLifecycle::testAddAndClose()
{
    DockerDaemon d;
    d.addNewWindow(0, "app", "title");
    int slot, cmd;
    
    // Drain any startup RescanWindows command first
    do {
        d.requestCommand(slot, cmd);
    } while (slot != -1 && cmd != -1);
    
    // The daemon should have enqueued a SetupAvailable command for the new window
    d.requestCommand(slot, cmd);
    QCOMPARE(slot, 0);
    QCOMPARE(cmd, 4005); // SetupAvailable

    // Now close the client and ensure the queue is empty
    d.onClientClosed(0);
    d.requestCommand(slot, cmd);
    QCOMPARE(slot, -1);
}

QTEST_MAIN(TestDockerDaemonLifecycle)
#include "test_dockerdaemon_lifecycle.moc"
