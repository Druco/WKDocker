#include <QtTest>
#include <QSettings>
#include "../configsettings.h"

class TestConfigSettingsSave : public QObject
{
    Q_OBJECT
private slots:
    void testSaveLoad();
};

void TestConfigSettingsSave::testSaveLoad()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test2.ini";
    QSettings settings(file, QSettings::IniFormat);
    ConfigSettings cfg(settings, "myapp");
    cfg.setConfigItem("Sticky", true);
    cfg.saveSettingsApp();

    QSettings settings2(file, QSettings::IniFormat);
    ConfigSettings cfg2(settings2, "myapp");
    bool sticky;
    cfg2.getConfigItem("Sticky", sticky);
    QVERIFY(sticky == true);
}

QTEST_MAIN(TestConfigSettingsSave)
#include "test_configsettings_save.moc"
