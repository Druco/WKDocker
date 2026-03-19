#include "defaulttrayitemfactory.h"
#include "trayitem.h"

TrayItem *DefaultTrayItemFactory::create(int slotIndex, const QString &windowName, const QString &windowTitle, ConfigSettings *configFile)
{
    return new TrayItem(slotIndex, windowName, windowTitle, configFile);
}
