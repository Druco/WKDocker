#include <QtTest>
#include "../dockerdaemon.h"

class TestDockerDaemonQueue : public QObject
{
    Q_OBJECT
private slots:
    void testEmptyQueue();
    void testEnqueueDequeue();
};

void TestDockerDaemonQueue::testEmptyQueue()
{
    DockerDaemon d;
    // The daemon may have enqueued RescanWindows command on startup,
    // so drain the queue first
    int slot, cmd;
    do {
        d.requestCommand(slot, cmd);
    } while (slot != -1 && cmd != -1);
    
    // Now verify queue is empty
    d.requestCommand(slot, cmd);
    QCOMPARE(slot, -1);
    QCOMPARE(cmd, -1);
}

void TestDockerDaemonQueue::testEnqueueDequeue()
{
    DockerDaemon d;
    // Drain any startup commands first
    int slot, cmd;
    do {
        d.requestCommand(slot, cmd);
    } while (slot != -1 && cmd != -1);
    
    // Now enqueue our test command
    d.toggleHideShow(2);
    d.requestCommand(slot, cmd);
    QCOMPARE(slot, 2);
    QCOMPARE(cmd, 4001);
}

QTEST_MAIN(TestDockerDaemonQueue)
#include "test_dockerdaemon_queue.moc"
