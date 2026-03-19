#ifndef TRAYITEMFACTORY_H
#define TRAYITEMFACTORY_H

#include <QString>

class TrayItem;
class ConfigSettings;

class TrayItemFactoryInterface
{
public:
    virtual ~TrayItemFactoryInterface() = default;
    virtual TrayItem *create(int slotIndex, const QString &windowName, const QString &windowTitle, ConfigSettings *configFile) = 0;
};

#endif // TRAYITEMFACTORY_H
