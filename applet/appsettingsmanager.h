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

#ifndef APPSETTINGSMANAGER_H
#define APPSETTINGSMANAGER_H

#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QSettings>

class AppSettingsManager
{
public:
    // Get cached QSettings instance (avoids creating new instance per method call)
    static QSettings& settings();

    // Get list of all remembered applications (excluding system groups)
    static QStringList getRememberedApps();

    // Check if a group is a system group (not user application data)
    static bool isSystemGroup(const QString &group);

    // Check if settings exist for an application
    static bool hasAppSettings(const QString &appKey);

    // Delete application settings
    static void deleteAppSettings(const QString &appKey);

    // Get all key-value pairs for an application (for UI display)
    static QVariantMap getAppSettings(const QString &appKey);

    // Get value of specific application setting
    static QVariant getAppSetting(const QString &appKey, const QString &settingKey, const QVariant &defaultValue = QVariant());
};

#endif // APPSETTINGSMANAGER_H
