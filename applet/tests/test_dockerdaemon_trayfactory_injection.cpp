#include <QtTest>
#include <memory>
#include <QString>

#include "../dockerdaemon.h"

class RecordingInvoker2 : public ShortcutInvokerInterface
{
public:
    RecordingInvoker2(bool validState)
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

class FakeTrayFactory : public TrayItemFactoryInterface
{
public:
    TrayItem *create(int slotIndex, const QString &windowName, const QString &windowTitle, ConfigSettings *configFile) override
    {
        m_called = true;
        m_lastSlot = slotIndex;
        m_lastName = windowName;
        m_lastTitle = windowTitle;
        // Use the real TrayItem (GUI) as other tests exercise it successfully
        return new TrayItem(slotIndex, windowName, windowTitle, configFile, true);
    }

    bool m_called{false};
    int m_lastSlot{-1};
    QString m_lastName;
    QString m_lastTitle;
};

class TestDockerDaemonTrayFactoryInjection : public QObject
{
    Q_OBJECT

private slots:
    void testAddNewWindowUsesFactoryAndInvokesShortcut();
};

void TestDockerDaemonTrayFactoryInjection::testAddNewWindowUsesFactoryAndInvokesShortcut()
{
    auto invoker = std::make_unique<RecordingInvoker2>(true);
    RecordingInvoker2 *invokerPtr = invoker.get();

    auto factory = std::make_unique<FakeTrayFactory>();
    FakeTrayFactory *factoryPtr = factory.get();

    DockerDaemon daemon(nullptr, std::move(factory), std::move(invoker));

    daemon.addNewWindow(2, QStringLiteral("testapp"), QStringLiteral("Test App"));

    // Verify factory was called correctly
    QVERIFY(factoryPtr->m_called);
    QVERIFY(factoryPtr->m_lastSlot == 2);
    QVERIFY(factoryPtr->m_lastName == QStringLiteral("testapp"));
    
    // Verify invoker was called (at least once for RescanWindows + SetupAvailable commands)
    QVERIFY(invokerPtr->invokeCount() >= 1);

    // Clean up the created window so the daemon destructor does not try to
    // delete the TrayItem again while Qt threads may still be running.
    daemon.onClientClosed(2);
}

QTEST_MAIN(TestDockerDaemonTrayFactoryInjection)
#include "test_dockerdaemon_trayfactory_injection.moc"
