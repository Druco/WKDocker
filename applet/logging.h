#ifndef WKDOCKER_LOGGING_H
#define WKDOCKER_LOGGING_H

#include <QString>
#include <QDebug>

namespace WKDocker {
namespace Logging {
    void logInfo(const QString &msg);
    void logWarn(const QString &msg);
}
}

#endif // WKDOCKER_LOGGING_H
