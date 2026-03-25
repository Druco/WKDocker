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

#include "appsettingsmanager.h"
#include "configsettings.h"
#include <QSettings>
#include <QDebug>

QSettings& AppSettingsManager::settings()
{
    return ConfigSettings::globalSettings();
}

// System groups that are not user application settings
static const QStringList& systemGroups()
{
    static const QStringList groups = Constants::SYSTEM_GROUPS;
    return groups;
}

bool AppSettingsManager::isSystemGroup(const QString &group)
{
    return systemGroups().contains(group);
}

QStringList AppSettingsManager::getRememberedApps()
{
    QSettings &s = settings();
    QStringList groups = s.childGroups();
    QStringList apps;

    for (const QString &group : groups) {
        // Skip system groups using extensible check
        if (isSystemGroup(group)) {
            continue;
        }
        apps.append(group);
    }

    return apps;
}

bool AppSettingsManager::hasAppSettings(const QString &appKey)
{
    QSettings &s = settings();
    s.beginGroup(appKey);
    bool hasContent = s.childKeys().size() > 0 || s.childGroups().size() > 0;
    s.endGroup();
    return hasContent;
}

void AppSettingsManager::deleteAppSettings(const QString &appKey)
{
    QSettings &s = settings();

    // Guard against deleting system groups
    if (isSystemGroup(appKey)) {
        qWarning() << "WKDocker: Refused to delete system group:" << appKey;
        return;
    }

    // Simple flat deletion - QSettings stores everything flat internally
    // so beginGroup + remove("") + endGroup is sufficient
    s.beginGroup(appKey);
    s.remove("");
    s.endGroup();
    // Remove the group header itself
    s.remove(appKey);
    s.sync();

    // Check for errors during sync
    if (s.status() != QSettings::NoError) {
        qWarning() << "WKDocker: Failed to sync settings after deleting app:" << appKey;
    }
}

// Note: Only reads flat key-value pairs from the group.
// Nested subgroups (if any) are not included in the returned map.
QVariantMap AppSettingsManager::getAppSettings(const QString &appKey)
{
    QVariantMap settingsMap;
    QSettings &s = settings();

    s.beginGroup(appKey);
    const QStringList keys = s.childKeys();
    for (const QString &key : keys) {
        settingsMap[key] = s.value(key);
    }
    s.endGroup();

    return settingsMap;
}

QVariant AppSettingsManager::getAppSetting(const QString &appKey, const QString &settingKey, const QVariant &defaultValue)
{
    QSettings &s = settings();
    s.beginGroup(appKey);
    QVariant value = s.value(settingKey, defaultValue);
    s.endGroup();
    return value;
}
