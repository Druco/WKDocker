#ifndef DEFAULTTRAYITEMFACTORY_H
#define DEFAULTTRAYITEMFACTORY_H

#include "trayitemfactory.h"

class DefaultTrayItemFactory : public TrayItemFactoryInterface
{
public:
    TrayItem *create(int slotIndex, const QString &windowName, const QString &windowTitle, ConfigSettings *configFile) override;
};

#endif // DEFAULTTRAYITEMFACTORY_H
