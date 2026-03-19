#include <QtTest>
#include <memory>
#include <QString>

#include "../dockerdaemon.h"

class RecordingInvoker : public ShortcutInvokerInterface
{
public:
    RecordingInvoker(bool validState)
        : m_valid(validState)
    {
    }

    bool isValid() const override
    {
        return m_valid;
    }

    void invokeShortcut(const QString &shortcutName) override
    {
        ++m_count;
        m_lastShortcut = shortcutName;
    }

    int invokeCount() const
    {
        return m_count;
    }

    QString lastShortcut() const
    {
        return m_lastShortcut;
    }

private:
    bool m_valid{true};
    int m_count{0};
    QString m_lastShortcut;
};

class TestDockerDaemonInjection : public QObject
{
    Q_OBJECT

private slots:
    void testUpdateConfigurationInvokesShortcut();
    void testUpdateConfigurationStillQueuesWhenInvokerInvalid();
};

void TestDockerDaemonInjection::testUpdateConfigurationInvokesShortcut()
{
    auto invoker = std::make_unique<RecordingInvoker>(true);
    RecordingInvoker *invokerPtr = invoker.get();
    DockerDaemon daemon(nullptr, nullptr, std::move(invoker));
    daemon.updateConfiguration(0);

    QCOMPARE(invokerPtr->invokeCount(), 1);
    QCOMPARE(invokerPtr->lastShortcut(), QStringLiteral("dockerCommandAvailable"));
}

void TestDockerDaemonInjection::testUpdateConfigurationStillQueuesWhenInvokerInvalid()
{
    auto invoker = std::make_unique<RecordingInvoker>(false);
    RecordingInvoker *invokerPtr = invoker.get();
    DockerDaemon daemon(nullptr, nullptr, std::move(invoker));
    daemon.updateConfiguration(2);

    int slot = -1;
    int command = -1;
    daemon.requestCommand(slot, command);

    QCOMPARE(slot, 2);
    QCOMPARE(command, 4005);
    QCOMPARE(invokerPtr->invokeCount(), 0);
}

QTEST_MAIN(TestDockerDaemonInjection)
#include "test_dockerdaemon_injection.moc"
