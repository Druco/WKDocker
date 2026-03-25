#ifndef WKDOCKER_TEST_HELPERS_H
#define WKDOCKER_TEST_HELPERS_H

#include <QAction>
#include <QMenu>
#include <QString>

namespace TestHelpers {

inline QAction *findActionRecursive(const QMenu *menu, const QString &text)
{
    if (!menu)
        return nullptr;

    for (QAction *action : menu->actions()) {
        if (action->text() == text)
            return action;
        if (QMenu *subMenu = action->menu()) {
            if (QAction *result = findActionRecursive(subMenu, text))
                return result;
        }
    }
    return nullptr;
}
}

#endif // WKDOCKER_TEST_HELPERS_H
