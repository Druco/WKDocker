#include <QtTest>
#include <QSettings>
#include "../configsettings.h"

class TestConfigSettingsAutoDock : public QObject
{
    Q_OBJECT
private slots:
    void testSaveLoadAutoDock();
};

void TestConfigSettingsAutoDock::testSaveLoadAutoDock()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test_autodock.ini";
    QSettings settings(file, QSettings::IniFormat);
    ConfigSettings cfg(settings, "myapp.autodock");
    cfg.setConfigItem(AUTODOCK_KEY, true);
    cfg.saveSettingsApp();

    QSettings settings2(file, QSettings::IniFormat);
    ConfigSettings cfg2(settings2, "myapp.autodock");
    bool enabled = false;
    cfg2.getConfigItem(AUTODOCK_KEY, enabled);
    QVERIFY(enabled == true);
}

QTEST_MAIN(TestConfigSettingsAutoDock)
#include "test_configsettings_autodock.moc"
