#ifndef SHORTCUTINVOKER_H
#define SHORTCUTINVOKER_H

#include <QString>

class ShortcutInvokerInterface
{
public:
    virtual ~ShortcutInvokerInterface() = default;
    virtual bool isValid() const = 0;
    virtual void invokeShortcut(const QString &shortcutName) = 0;
};

#endif // SHORTCUTINVOKER_H
