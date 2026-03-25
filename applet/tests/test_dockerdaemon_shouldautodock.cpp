#include <QtTest>
#include <QSettings>
#include <QFile>
#include "../dockerdaemon.h"

class TestDockerDaemonAutoDock : public QObject
{
    Q_OBJECT
private slots:
    void testExactAppAndCaptionReturnsTrue();
    void testWrongCaptionReturnsFalse();
    void testWrongAppKeyReturnsFalse();
};

void TestDockerDaemonAutoDock::testExactAppAndCaptionReturnsTrue()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test_dd_autodock1.ini";
    QSettings settings(file, QSettings::IniFormat);

    // Prepare config: appKey with AUTODOCK=true and matching DOCKED_CAPTION
    ConfigSettings cfg(settings, QStringLiteral("MyAppKey"));
    cfg.setConfigItem(AUTODOCK_KEY, true);
    cfg.setConfigItem(DOCKED_CAPTION_KEY, QStringLiteral("MyWindowTitle"));
    cfg.saveSettingsApp();

    DockerDaemon daemon(nullptr, nullptr, nullptr);
    daemon.setConfigFile(settings);

    bool enabled = false;
    daemon.shouldAutoDock(QStringLiteral("MyAppKey"), QStringLiteral("MyWindowTitle"), enabled);
    QVERIFY2(enabled == true, "Should return true for exact appKey+caption match");
}

void TestDockerDaemonAutoDock::testWrongCaptionReturnsFalse()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test_dd_autodock2.ini";
    QSettings settings(file, QSettings::IniFormat);

    // Prepare config with AUTODOCK=true but caption doesn't match
    ConfigSettings cfg(settings, QStringLiteral("MyAppKey"));
    cfg.setConfigItem(AUTODOCK_KEY, true);
    cfg.setConfigItem(DOCKED_CAPTION_KEY, QStringLiteral("SavedTitle"));
    cfg.saveSettingsApp();

    DockerDaemon daemon(nullptr, nullptr, nullptr);
    daemon.setConfigFile(settings);

    bool enabled = true;
    daemon.shouldAutoDock(QStringLiteral("MyAppKey"), QStringLiteral("DifferentTitle"), enabled);
    QVERIFY2(enabled == false, "Should return false when caption doesn't match");
}

void TestDockerDaemonAutoDock::testWrongAppKeyReturnsFalse()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test_dd_autodock3.ini";
    QSettings settings(file, QSettings::IniFormat);

    // Prepare config for MyAppKey
    ConfigSettings cfg(settings, QStringLiteral("MyAppKey"));
    cfg.setConfigItem(AUTODOCK_KEY, true);
    cfg.setConfigItem(DOCKED_CAPTION_KEY, QStringLiteral("MyWindowTitle"));
    cfg.saveSettingsApp();

    DockerDaemon daemon(nullptr, nullptr, nullptr);
    daemon.setConfigFile(settings);

    // Query for different app
    bool enabled = true;
    daemon.shouldAutoDock(QStringLiteral("OtherAppKey"), QStringLiteral("MyWindowTitle"), enabled);
    QVERIFY2(enabled == false, "Should return false when appKey doesn't match");
}

QTEST_MAIN(TestDockerDaemonAutoDock)
#include "test_dockerdaemon_shouldautodock.moc"
