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

#ifndef CONFIGMODULE_H
#define CONFIGMODULE_H

#include <QWidget>
#include <QObject>
#include <QVariant>
#include <QString>
#include <QItemSelection>
#include <QDBusInterface>

#include <KCModule>
#include <KPluginMetaData>
#include <KPluginFactory>

class QCheckBox;
class QLineEdit;
class QTableView;
class QPushButton;
class AppSettingsModel;

class WKDockerConfigFactory : public KPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.KPluginFactory" FILE "kcm_wkdocker.json")
    Q_INTERFACES(KPluginFactory)

protected:
    QObject *create(const char *iface, QWidget *parentWidget, QObject *parent, const QVariantList &args) override;
};


class WKDockerConfigModule : public KCModule
{
    Q_OBJECT

public:
    // Legacy factory-style constructor for KWin scripted config
    explicit WKDockerConfigModule(QWidget *parent = nullptr, const QVariantList &args = QVariantList());
    ~WKDockerConfigModule() override;

    void load() override;
    void save() override;
    void defaults() override;

public slots:
    void initialize();
    void onRemoveSelectedClicked();
    void onRemoveAllClicked();

private:
    void initUI();
    void loadSettings();
    void sendSettingsChangedSignal();
    void updateButtonsState();

    QCheckBox *m_loggingCheckBox;
    QLineEdit *m_shortcutLineEdit;
    QTableView *m_appsTableView;
    QPushButton *m_removeSelectedButton;
    QPushButton *m_removeAllButton;

    AppSettingsModel *m_appsModel;
    QDBusInterface *m_dbusIface;

    bool m_originalLoggingEnabled;
    QString m_originalShortcut;
};

#endif
