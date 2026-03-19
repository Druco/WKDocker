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
    int slot, cmd;
    d.requestCommand(slot, cmd);
    QCOMPARE(slot, -1);
    QCOMPARE(cmd, -1);
}

void TestDockerDaemonQueue::testEnqueueDequeue()
{
    DockerDaemon d;
    d.toggleHideShow(2);
    int slot, cmd;
    d.requestCommand(slot, cmd);
    QCOMPARE(slot, 2);
    QCOMPARE(cmd, 4001);
}

QTEST_MAIN(TestDockerDaemonQueue)
#include "test_dockerdaemon_queue.moc"
