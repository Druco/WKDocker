/*
 *  Copyright (C) 2026 Eduard Litovskikh <erfea.tux@gmail.com>
 *
 * This is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This software is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this software; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307,
 * USA.
 */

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
