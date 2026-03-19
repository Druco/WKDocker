#include "defaultshortcutinvoker.h"

namespace {
constexpr char SCRIPT_SERVICE_NAME[] = "org.kde.kglobalaccel";
constexpr char SCRIPT_OBJECT_PATH[] = "/component/kwin";
}

DefaultShortcutInvoker::DefaultShortcutInvoker()
    : m_iface(SCRIPT_SERVICE_NAME, SCRIPT_OBJECT_PATH)
{
}

bool DefaultShortcutInvoker::isValid() const
{
    return m_iface.isValid();
}

void DefaultShortcutInvoker::invokeShortcut(const QString &shortcutName)
{
    if (m_iface.isValid()) {
        m_iface.call("invokeShortcut", shortcutName);
    }
}
