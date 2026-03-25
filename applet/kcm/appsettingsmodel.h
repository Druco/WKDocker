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

#ifndef APPSETTINGSMODEL_H
#define APPSETTINGSMODEL_H

#include <QAbstractTableModel>
#include <QString>
#include <QStringList>
#include <QVariant>

class AppSettingsModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    // Table columns
    enum Column {
        ColumnAppName = 0,      // Application name (resourceClass)
        ColumnAutoDock = 1,    // Whether auto-dock is enabled
        ColumnCaption = 2,     // Caption when remembered
        ColumnCount = 3
    };

    explicit AppSettingsModel(QObject *parent = nullptr);

    // QAbstractTableModel interface
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // Additional methods
    QString appNameAt(int row) const;
    void refresh();                                    // Re-read from QSettings
    void deleteApp(int row);                           // Delete application
    void deleteApps(const QModelIndexList &rows);      // Delete selected

private:
    struct AppInfo {
        QString appName;
        bool autoDockEnabled;
        QString dockedCaption;
    };

    QList<AppInfo> m_apps;
};

#endif // APPSETTINGSMODEL_H
