#include "logging.h"
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>
#include <QDir>
#include <QLatin1String>
#include <Qt>

namespace {
QString logFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QLatin1String("/wkdocker.log");
}

void writeLine(const QString &level, const QString &msg)
{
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
}
}
