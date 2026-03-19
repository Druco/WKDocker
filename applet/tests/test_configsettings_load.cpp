#include <QtTest>
#include <QSettings>
#include "../configsettings.h"

class TestConfigSettingsLoad : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase() {}
    void cleanupTestCase() {}
    void testPrecedence();
};

void TestConfigSettingsLoad::testPrecedence()
{
    QTemporaryDir tmp;
    QString file = tmp.path() + "/test.ini";
    QSettings settings(file, QSettings::IniFormat);
    settings.beginGroup("_GLOBAL_DEFAULTS");
    settings.setValue("SkipPager", true);
    settings.endGroup();

    settings.beginGroup("myapp");
    settings.setValue("SkipPager", false);
    settings.endGroup();

    ConfigSettings cfg(settings, "myapp");
    bool skipPager;
    cfg.getConfigItem("SkipPager", skipPager);
    QVERIFY(skipPager == false);
}

QTEST_MAIN(TestConfigSettingsLoad)
#include "test_configsettings_load.moc"
