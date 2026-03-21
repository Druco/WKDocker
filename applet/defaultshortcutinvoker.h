#ifndef DEFAULTSHORTCUTINVOKER_H
#define DEFAULTSHORTCUTINVOKER_H

#include "shortcutinvoker.h"
#include <QtDBus/QDBusInterface>
#include <QtDBus/QDBusMessage>
#include <QString>
#include <QDebug>

class DefaultShortcutInvoker : public ShortcutInvokerInterface
{
public:
    DefaultShortcutInvoker();
    bool isValid() const override;
    void invokeShortcut(const QString &shortcutName) override;

private:
    QDBusInterface m_iface;
};

#endif // DEFAULTSHORTCUTINVOKER_H
