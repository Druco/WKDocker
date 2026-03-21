#include "defaultshortcutinvoker.h"
#include "logging.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QString>
#include <QStringLiteral>

namespace {
constexpr char SCRIPT_SERVICE_NAME[] = "org.kde.kglobalaccel";
// Try the common object path used by KWin. Some environments expose a
// slightly different path; we construct the interface with the
// well-known interface name too, which improves isValid() detection.
constexpr char SCRIPT_OBJECT_PATH[] = "/component/kwin";
constexpr char SCRIPT_INTERFACE[] = "org.kde.kglobalaccel.Component";
}

DefaultShortcutInvoker::DefaultShortcutInvoker()
    : m_iface(SCRIPT_SERVICE_NAME, SCRIPT_OBJECT_PATH, SCRIPT_INTERFACE)
{
    if (!m_iface.isValid()) {
        qWarning("DefaultShortcutInvoker: QDBusInterface for kglobalaccel is not valid. Hotkey invocations may fail.");
    }
}

bool DefaultShortcutInvoker::isValid() const
{
    return m_iface.isValid();
}

void DefaultShortcutInvoker::invokeShortcut(const QString &shortcutName)
{
    // Prefer calling via the prepared interface when valid
    if (m_iface.isValid()) {
        QDBusMessage reply = m_iface.call("invokeShortcut", shortcutName);
        if (reply.type() == QDBusMessage::MessageType::ErrorMessage) {
            WKDocker::Logging::logWarn(QString("DefaultShortcutInvoker: invokeShortcut failed for %1: %2").arg(shortcutName, reply.errorMessage()));
        }
        return;
    }

    // Fallback: attempt a direct DBus call on the session bus. Some setups
    // report the QDBusInterface as invalid but will still respond to direct
    // calls; try that before giving up.
    QDBusMessage msg = QDBusMessage::createMethodCall(QStringLiteral("org.kde.kglobalaccel"),
                                                      QStringLiteral("/component/kwin"),
                                                      QStringLiteral("org.kde.kglobalaccel.Component"),
                                                      QStringLiteral("invokeShortcut"));
    msg << shortcutName;
    QDBusMessage reply = QDBusConnection::sessionBus().call(msg);
    if (reply.type() == QDBusMessage::MessageType::ErrorMessage) {
        WKDocker::Logging::logWarn(QString("DefaultShortcutInvoker: fallback invokeShortcut failed for %1: %2").arg(shortcutName, reply.errorMessage()));
    } else {
        WKDocker::Logging::logInfo(QString("DefaultShortcutInvoker: fallback invokeShortcut succeeded for %1").arg(shortcutName));
    }
}
