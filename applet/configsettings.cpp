/*
 *  Copyright (C) 2025 Bruce Anderson <bcom@andtru.org>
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

#include "configsettings.h"
#include <QCoreApplication>

// Uses static lambda for thread-safe lazy init before first QSettings creation.
// Equivalent to static function but guarantees inline execution order.
static void ensureSettingsInitialized()
{
    // QSettings determines config file path from org/app names.
    // We must set them BEFORE the first QSettings instance is created
    // to ensure all static QSettings instances point to the same file.
    static bool initialized = []() {
        if (QCoreApplication::organizationName().isEmpty()) {
            QCoreApplication::setOrganizationName(Constants::ORG_NAME);
            QCoreApplication::setApplicationName(Constants::APP_NAME);
        }
        return true;
    }();
    Q_UNUSED(initialized);
}

QSettings& ConfigSettings::globalSettings()
{
    ensureSettingsInitialized();
    static QSettings settings;
    return settings;
}

ConfigSettings::ConfigSettings(QSettings& configFile, QString windowName) :
    m_configFile(configFile)
{
    m_windowName = windowName;

    m_configFile.beginGroup("_GLOBAL_DEFAULTS");
    m_customIcon           = m_configFile.value(CUSTOM_ICON_KEY,           DEFAULT_CustomIcon).toString();
    m_balloonOnTitleChange = m_configFile.value(BALLOON_TITLE_CHANGE_KEY,  DEFAULT_BalloonOnTitleChange).toBool();
    m_sticky               = m_configFile.value(STICKY_KEY,                DEFAULT_Sticky).toBool();
    m_skipPager            = m_configFile.value(SKIP_PAGER_KEY,            DEFAULT_SkipPager).toBool();
    m_skipTaskbar          = m_configFile.value(SKIP_TASKBAR_KEY,          DEFAULT_SkipTaskbar).toBool();
    m_iconifyIfMinimized   = m_configFile.value(ICONIFY_IF_MINIMIZED_KEY,  DEFAULT_IconifyIfMinimized).toBool();
    m_lockToDesktop        = m_configFile.value(LOCK_TO_DESKTOP_KEY,       DEFAULT_LockToDesktop).toBool();
    m_balloonOnTitleChange = m_configFile.value(BALLOON_TITLE_CHANGE_KEY,  DEFAULT_BalloonOnTitleChange).toBool();
    m_autoDockOnLaunch     = m_configFile.value(AUTODOCK_KEY,             DEFAULT_AutoDockOnLaunch).toBool();
    m_configFile.endGroup();

    m_configFile.beginGroup(m_windowName);
    m_customIcon           = m_configFile.value(CUSTOM_ICON_KEY,           m_customIcon).toString();
    m_dockedCaption        = m_configFile.value(DOCKED_CAPTION_KEY,        DEFAULT_DockedCaption).toString();
    m_balloonOnTitleChange = m_configFile.value(BALLOON_TITLE_CHANGE_KEY,  m_balloonOnTitleChange).toBool();
    m_sticky               = m_configFile.value(STICKY_KEY,                m_sticky).toBool();
    m_skipPager            = m_configFile.value(SKIP_PAGER_KEY,            m_skipPager).toBool();
    m_skipTaskbar          = m_configFile.value(SKIP_TASKBAR_KEY,          m_skipTaskbar).toBool();
    m_iconifyIfMinimized   = m_configFile.value(ICONIFY_IF_MINIMIZED_KEY,  m_iconifyIfMinimized).toBool();
    m_lockToDesktop        = m_configFile.value(LOCK_TO_DESKTOP_KEY,       m_lockToDesktop).toBool();
    m_balloonOnTitleChange = m_configFile.value(BALLOON_TITLE_CHANGE_KEY,  m_balloonOnTitleChange).toBool();
    m_autoDockOnLaunch     = m_configFile.value(AUTODOCK_KEY,             m_autoDockOnLaunch).toBool();
    m_configFile.endGroup();

};

void ConfigSettings::getConfigItem(QString key, bool& val)
{
    if (key == STICKY_KEY)
        val = m_sticky;
    else if (key == SKIP_PAGER_KEY)
        val = m_skipPager;
    else if (key == SKIP_TASKBAR_KEY)
        val = m_skipTaskbar;
    else if (key == ICONIFY_IF_MINIMIZED_KEY)
        val = m_iconifyIfMinimized;
    else if (key == LOCK_TO_DESKTOP_KEY)
        val = m_lockToDesktop;
    else if (key == BALLOON_TITLE_CHANGE_KEY)
        val = m_balloonOnTitleChange;
    else if (key == AUTODOCK_KEY)
        val = m_autoDockOnLaunch;
    else
        val = false;
}

void ConfigSettings::getConfigItem(QString key, bool& val, bool dummy)
{
    Q_UNUSED(dummy);
    getConfigItem(key, val);
}

void ConfigSettings::getConfigItem(QString key, QString& val)
{
    if (key == CUSTOM_ICON_KEY)
        val = m_customIcon;
    else if (key == DOCKED_CAPTION_KEY)
        val = m_dockedCaption;
}

void ConfigSettings::setConfigItem(QString key, bool val)
{
    if (key == STICKY_KEY)
        m_sticky = val;
    else if (key == SKIP_PAGER_KEY)
        m_skipPager = val;
    else if (key == SKIP_TASKBAR_KEY)
        m_skipTaskbar = val;
    else if (key == ICONIFY_IF_MINIMIZED_KEY)
        m_iconifyIfMinimized = val;
    else if (key == LOCK_TO_DESKTOP_KEY)
        m_lockToDesktop = val;
    else if (key == BALLOON_TITLE_CHANGE_KEY)
        m_balloonOnTitleChange = val;
    else if (key == AUTODOCK_KEY)
        m_autoDockOnLaunch = val;
}

void ConfigSettings::setConfigItem(QString key, QString val)
{
    if (key == CUSTOM_ICON_KEY)
        m_customIcon = val;
    else if (key == DOCKED_CAPTION_KEY)
        m_dockedCaption = val;
}

void ConfigSettings::saveSettingsGlobal()
{
    m_configFile.beginGroup("_GLOBAL_DEFAULTS");
    m_configFile.setValue(CUSTOM_ICON_KEY,    m_customIcon);
    m_configFile.setValue(STICKY_KEY,                m_sticky);
    m_configFile.setValue(SKIP_PAGER_KEY,            m_skipPager);
    m_configFile.setValue(SKIP_TASKBAR_KEY,          m_skipTaskbar);
    m_configFile.setValue(ICONIFY_IF_MINIMIZED_KEY,  m_iconifyIfMinimized);
    m_configFile.setValue(LOCK_TO_DESKTOP_KEY,       m_lockToDesktop);
    m_configFile.setValue(BALLOON_TITLE_CHANGE_KEY,  m_balloonOnTitleChange);
    m_configFile.setValue(AUTODOCK_KEY,              m_autoDockOnLaunch);
    m_configFile.endGroup();
    // Ensure changes are flushed to disk so other processes/tests can see them immediately
    m_configFile.sync();
}

void ConfigSettings::saveSettingsApp()
{
    m_configFile.beginGroup(m_windowName);
    m_configFile.setValue(CUSTOM_ICON_KEY,    m_customIcon);
    m_configFile.setValue(DOCKED_CAPTION_KEY, m_dockedCaption);
    m_configFile.setValue(STICKY_KEY,                m_sticky);
    m_configFile.setValue(SKIP_PAGER_KEY,            m_skipPager);
    m_configFile.setValue(SKIP_TASKBAR_KEY,          m_skipTaskbar);
    m_configFile.setValue(ICONIFY_IF_MINIMIZED_KEY,  m_iconifyIfMinimized);
    m_configFile.setValue(LOCK_TO_DESKTOP_KEY,       m_lockToDesktop);
    m_configFile.setValue(BALLOON_TITLE_CHANGE_KEY,  m_balloonOnTitleChange);
    m_configFile.setValue(AUTODOCK_KEY,              m_autoDockOnLaunch);
    m_configFile.endGroup();
    // Ensure changes are flushed to disk so other processes/tests can see them immediately
    m_configFile.sync();
}

bool ConfigSettings::isLoggingEnabled()
{
    QSettings &s = globalSettings();
    s.beginGroup("_GLOBAL_DEFAULTS");
    bool enabled = s.value(LOGGING_ENABLED_KEY, DEFAULT_LoggingEnabled).toBool();
    s.endGroup();
    return enabled;
}

void ConfigSettings::setGlobalLoggingEnabled(bool enabled)
{
    QSettings &s = globalSettings();
    s.beginGroup("_GLOBAL_DEFAULTS");
    s.setValue(LOGGING_ENABLED_KEY, enabled);
    s.endGroup();
    s.sync();
}

QString ConfigSettings::getPickShortcut()
{
    QSettings &s = globalSettings();
    s.beginGroup("_GLOBAL_DEFAULTS");
    QString shortcut = s.value(PICK_SHORTCUT_KEY, DEFAULT_PickShortcut).toString();
    s.endGroup();
    return shortcut;
}

void ConfigSettings::setPickShortcut(const QString &shortcut)
{
    QSettings &s = globalSettings();
    // Validate: never save empty string, use default instead
    QString validShortcut = shortcut.isEmpty() ? DEFAULT_PickShortcut : shortcut;
    s.beginGroup("_GLOBAL_DEFAULTS");
    s.setValue(PICK_SHORTCUT_KEY, validShortcut);
    s.endGroup();
    s.sync();
}
