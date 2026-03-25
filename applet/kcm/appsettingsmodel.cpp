/*
 *  Copyright (C) 2025 Eduard Litovskikh <erfea.tux@gmail.com>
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

#include "appsettingsmodel.h"
#include "../appsettingsmanager.h"
#include <algorithm>
#include <functional>

AppSettingsModel::AppSettingsModel(QObject *parent)
    : QAbstractTableModel(parent)
{
    refresh();
}

int AppSettingsModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return m_apps.size();
}

int AppSettingsModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return ColumnCount;
}

QVariant AppSettingsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    if (index.row() >= m_apps.size())
        return QVariant();

    const AppInfo &app = m_apps.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case ColumnAppName:
                return app.appName;
            case ColumnAutoDock:
                return app.autoDockEnabled ? tr("Yes") : tr("No");
            case ColumnCaption:
                return app.dockedCaption;
            default:
                return QVariant();
        }
    }

    if (role == Qt::ToolTipRole) {
        switch (index.column()) {
            case ColumnAppName:
                return tr("Resource class: %1").arg(app.appName);
            case ColumnAutoDock:
                return app.autoDockEnabled ?
                    tr("Auto-dock is enabled") :
                    tr("Auto-dock is disabled");
            case ColumnCaption:
                return tr("Window caption when remembered: %1").arg(app.dockedCaption);
            default:
                return QVariant();
        }
    }

    return QVariant();
}

Qt::ItemFlags AppSettingsModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::ItemIsEnabled;

    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

QVariant AppSettingsModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();

    if (orientation != Qt::Horizontal)
        return QVariant();

    switch (section) {
        case ColumnAppName:
            return tr("Application");
        case ColumnAutoDock:
            return tr("Auto-Dock");
        case ColumnCaption:
            return tr("Window Caption");
        default:
            return QVariant();
    }
}

QString AppSettingsModel::appNameAt(int row) const
{
    if (row < 0 || row >= m_apps.size())
        return QString();
    return m_apps.at(row).appName;
}

void AppSettingsModel::refresh()
{
    beginResetModel();
    m_apps.clear();

    QStringList apps = AppSettingsManager::getRememberedApps();
    for (const QString &appName : apps) {
        AppInfo info;
        info.appName = appName;
        info.autoDockEnabled = AppSettingsManager::getAppSetting(
            appName, "AutoDockOnLaunch", false).toBool();
        info.dockedCaption = AppSettingsManager::getAppSetting(
            appName, "DockedCaption", QString()).toString();
        m_apps.append(info);
    }

    endResetModel();
}

void AppSettingsModel::deleteApp(int row)
{
    if (row < 0 || row >= m_apps.size())
        return;

    QString appName = m_apps.at(row).appName;
    AppSettingsManager::deleteAppSettings(appName);

    beginRemoveRows(QModelIndex(), row, row);
    m_apps.removeAt(row);
    endRemoveRows();
}

void AppSettingsModel::deleteApps(const QModelIndexList &rows)
{
    // Sort rows in descending order to avoid index shifting issues
    QList<int> rowIndices;
    for (const QModelIndex &idx : rows) {
        if (idx.row() < 0) continue;  // Guard against invalid indices
        rowIndices.append(idx.row());
    }
    std::sort(rowIndices.begin(), rowIndices.end(), std::greater<>());

    for (int row : rowIndices) {
        deleteApp(row);
    }
}
