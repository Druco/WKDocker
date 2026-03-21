// Unit test for DockerDaemon invokeShortcut retry behavior
#include <QtTest>
#include "dockerdaemon.h"
#include "shortcutinvoker.h"
#include <memory>

class MockInvoker : public ShortcutInvokerInterface {
public:
    MockInvoker() : m_valid(false), m_called(0) {}
    bool isValid() const override { return m_valid; }
    void invokeShortcut(const QString &name) override { ++m_called; m_last = name; }

    void setValid(bool v) { m_valid = v; }
    int called() const { return m_called; }
    QString last() const { return m_last; }

private:
    bool m_valid;
    int m_called;
    QString m_last;
};

class TestDockerDaemonShortcutRetry : public QObject {
    Q_OBJECT

private slots:
    void test_retryStopsWhenInvokerBecomesValid();
};

void TestDockerDaemonShortcutRetry::test_retryStopsWhenInvokerBecomesValid()
{
    MockInvoker *invoker = new MockInvoker();
    std::unique_ptr<ShortcutInvokerInterface> inv(invoker);

    DockerDaemon daemon(nullptr, nullptr, std::move(inv));

    // Initially invalid; invokeShortcut should start the retry timer
    daemon.updateConfiguration(0);

    // SHORTCUT_RETRY_INTERVAL_MS is an implementation detail; use the known
    // interval (1000ms) for timing in the test instead of referencing the
    // private constant.
    QTest::qWait(1000 * 2 + 100);

    // Make the invoker valid and wait for next retry to invoke
    invoker->setValid(true);

    QTest::qWait(1000 * 2 + 200);

    QVERIFY(invoker->called() >= 1);
    QCOMPARE(invoker->last(), QStringLiteral("dockerCommandAvailable"));
}

QTEST_MAIN(TestDockerDaemonShortcutRetry)
#include "test_dockerdaemon_shortcut_retry.moc"
