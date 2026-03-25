#include "logging.h"
#include "configsettings.h"
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>
#include <QDir>
#include <QLatin1String>
#include <Qt>
#include <atomic>
#include <mutex>

namespace {
// Module-level flag - initialized lazily on first access to respect saved config
// Use atomic for thread-safe lazy initialization with mutex protection
std::atomic<bool> s_loggingEnabled(true);
std::atomic<bool> s_loggingInitialized(false);
std::mutex s_initMutex;
std::mutex s_logWriteMutex;

void ensureLoggingInitialized()
{
    // Double-checked locking pattern with mutex
    if (!s_loggingInitialized.load(std::memory_order_acquire)) {
        std::lock_guard<std::mutex> lock(s_initMutex);
        if (!s_loggingInitialized.load(std::memory_order_acquire)) {
            s_loggingEnabled.store(ConfigSettings::isLoggingEnabled(), std::memory_order_seq_cst);
            s_loggingInitialized.store(true, std::memory_order_release);
        }
    }
}

QString logFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QLatin1String("/wkdocker.log");
}

void writeLine(const QString &level, const QString &msg)
{
    // Thread-safe: lock held during check+write to prevent race:
    // Thread A checks enabled, Thread B disables, Thread A writes.
    std::lock_guard<std::mutex> lock(s_logWriteMutex);
    if (!WKDocker::Logging::isLoggingEnabled()) {
        return;
    }
    QFile f(logFilePath());
    if (!f.open(QIODevice::Append | QIODevice::Text))
        return;
    QTextStream ts(&f);
    ts << QDateTime::currentDateTime().toString(Qt::ISODate) << " " << level << " " << msg << "\n";
}
}

namespace WKDocker {
namespace Logging {
    void logInfo(const QString &msg) { writeLine("INFO", msg); }
    void logWarn(const QString &msg) { writeLine("WARN", msg); }

    bool isLoggingEnabled()
    {
        // Lazy initialization on first access
        ensureLoggingInitialized();
        // Use atomic load to read cached value
        return s_loggingEnabled.load(std::memory_order_acquire);
    }

    void setLoggingEnabled(bool enabled)
    {
        s_loggingEnabled.store(enabled, std::memory_order_release);
        // Persist to config (but don't read back - use local cache)
        ConfigSettings::setGlobalLoggingEnabled(enabled);
    }
}
}
