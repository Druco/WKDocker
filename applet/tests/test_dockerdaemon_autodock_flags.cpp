#include <QtTest>
#include <QSettings>
#include <QFile>
#include "../dockerdaemon.h"

class TestDockerDaemonAutoDockFlags : public QObject
{
    Q_OBJECT
private slots:
    void testAddNewWindowSetsAutoDock();
    void testDoUndockClearsAutoDock();
};

void TestDockerDaemonAutoDockFlags::testAddNewWindowSetsAutoDock()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test_dd_addset.ini";
    QSettings settings(file, QSettings::IniFormat);

    DockerDaemon daemon;
    daemon.setConfigFile(settings);

    // Add a window which should cause the daemon to mark AutoDockOnLaunch = true
    daemon.addNewWindow(0, "MyAppKey", "title");

    // Read the file directly to ensure the key was written
    QSettings check(file, QSettings::IniFormat);
    bool got = check.value("MyAppKey/" AUTODOCK_KEY, false).toBool();
    QCOMPARE(got, true);
}

void TestDockerDaemonAutoDockFlags::testDoUndockClearsAutoDock()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test_dd_undock.ini";
    QSettings settings(file, QSettings::IniFormat);

    DockerDaemon daemon;
    daemon.setConfigFile(settings);

    // Dock then undock
    daemon.addNewWindow(0, "MyAppKey", "title");
    // Ensure initial state true
    QSettings check1(file, QSettings::IniFormat);
    bool before = check1.value("MyAppKey/" AUTODOCK_KEY, false).toBool();
    QCOMPARE(before, true);

    // Now undock which should clear the flag
    daemon.doUndock(0);

    QSettings check2(file, QSettings::IniFormat);
    bool after = check2.value("MyAppKey/" AUTODOCK_KEY, true).toBool();
    // Expect false after undock
    QCOMPARE(after, false);
}

QTEST_MAIN(TestDockerDaemonAutoDockFlags)
#include "test_dockerdaemon_autodock_flags.moc"
