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

#include "configmodule.h"
#include "appsettingsmodel.h"
#include "../appsettingsmanager.h"
#include "../configsettings.h"
#include "../constants.h"

#include <QCoreApplication>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include <QHeaderView>
#include <QMessageBox>
#include <QSortFilterProxyModel>

#include <QtDBus/QDBusInterface>
#include <QtDBus/QDBusMessage>

// Note: KPluginFactory metadata is declared in the header (kcm_wkdocker.json)

// Provide KPluginFactory-based legacy factory for KWin scripted configs
// Factory implemented in header as WKDockerConfigFactory

QObject *WKDockerConfigFactory::create(const char *iface, QWidget *parentWidget, QObject *parent, const QVariantList &args)
{
    Q_UNUSED(parent);
    if (qstrcmp(iface, "KCModule") != 0)
        return nullptr;
    WKDockerConfigModule *module = new WKDockerConfigModule(parentWidget, args);
    module->initialize();
    return module;
}

// Legacy factory-style constructor: takes QWidget* and QVariantList args
WKDockerConfigModule::WKDockerConfigModule(QWidget *parent, const QVariantList &args)
    : KCModule(parent, KPluginMetaData())
    , m_appsModel(nullptr)
    , m_dbusIface(new QDBusInterface("org.andtru.wkdocker", "/docker",
                                     "org.andtru.wkdocker.DockerDaemon", QDBusConnection::sessionBus(), this))
    , m_originalLoggingEnabled(true)
    , m_originalShortcut()
{
    Q_UNUSED(args);
    // Initialize QSettings organization/app name to ensure correct config file path
    QCoreApplication::setOrganizationName(Constants::ORG_NAME);
    QCoreApplication::setApplicationName(Constants::APP_NAME);

    // Warn if D-Bus is not available (daemon may not be running)
    if (!m_dbusIface->isValid()) {
        qWarning() << "WKDocker KCM: D-Bus interface not valid - daemon may not be running";
    }
    // Note: initialize() must be called after construction (e.g., from KPluginFactory::create)
}

WKDockerConfigModule::~WKDockerConfigModule()
{
    // m_appsModel is a child of widget() and will be automatically deleted
    // by Qt's parent-child ownership mechanism
}

void WKDockerConfigModule::initialize()
{
    loadSettings();
    initUI();
    load();
}

void WKDockerConfigModule::initUI()
{
    // In KF6, KCModule doesn't extend QWidget. Use widget() to get the actual widget.
    QWidget *w = widget();
    QVBoxLayout *mainLayout = new QVBoxLayout(w);

    QGroupBox *globalGroup = new QGroupBox(tr("Global Settings"), w);
    QGridLayout *globalLayout = new QGridLayout(globalGroup);

    m_loggingCheckBox = new QCheckBox(tr("Enable logging to file"), w);
    connect(m_loggingCheckBox, &QCheckBox::toggled, this, &KCModule::markAsChanged);
    globalLayout->addWidget(m_loggingCheckBox, 0, 0, 1, 2);

    QLabel *shortcutLabel = new QLabel(tr("Pick window shortcut:"), w);
    globalLayout->addWidget(shortcutLabel, 1, 0);

    m_shortcutLineEdit = new QLineEdit(w);
    m_shortcutLineEdit->setPlaceholderText(DEFAULT_PickShortcut);
    m_shortcutLineEdit->setMinimumWidth(150);
    connect(m_shortcutLineEdit, &QLineEdit::textChanged, this, &KCModule::markAsChanged);
    globalLayout->addWidget(m_shortcutLineEdit, 1, 1, Qt::AlignLeft);

    globalLayout->setRowStretch(2, 1);
    mainLayout->addWidget(globalGroup);

    QGroupBox *appsGroup = new QGroupBox(tr("Remembered Applications"), w);
    QVBoxLayout *appsLayout = new QVBoxLayout(appsGroup);

    QLabel *infoLabel = new QLabel(
        tr("These applications have been docked and their settings are remembered. "
        "Remove an entry to reset that application's dock configuration."),
        w);
    infoLabel->setWordWrap(true);
    appsLayout->addWidget(infoLabel);

    m_appsModel = new AppSettingsModel(w);

    QSortFilterProxyModel *proxyModel = new QSortFilterProxyModel(w);
    proxyModel->setSourceModel(m_appsModel);

    m_appsTableView = new QTableView(w);
    m_appsTableView->setModel(proxyModel);
    m_appsTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_appsTableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_appsTableView->setAlternatingRowColors(true);
    m_appsTableView->setSortingEnabled(true);
    m_appsTableView->resizeColumnsToContents();

    connect(m_appsTableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, [this](const QItemSelection &, const QItemSelection &) {
                bool hasSelection = m_appsTableView->selectionModel()->hasSelection();
                m_removeSelectedButton->setEnabled(hasSelection);
            });

    appsLayout->addWidget(m_appsTableView);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    m_removeSelectedButton = new QPushButton(tr("Remove Selected"), w);
    m_removeSelectedButton->setEnabled(false);
    connect(m_removeSelectedButton, &QPushButton::clicked, this, &WKDockerConfigModule::onRemoveSelectedClicked);
    buttonLayout->addWidget(m_removeSelectedButton);

    m_removeAllButton = new QPushButton(tr("Remove All"), w);
    connect(m_removeAllButton, &QPushButton::clicked, this, &WKDockerConfigModule::onRemoveAllClicked);
    buttonLayout->addWidget(m_removeAllButton);

    appsLayout->addLayout(buttonLayout);
    mainLayout->addWidget(appsGroup);
    mainLayout->addStretch();
}

void WKDockerConfigModule::loadSettings()
{
    m_originalLoggingEnabled = ConfigSettings::isLoggingEnabled();
    m_originalShortcut = ConfigSettings::getPickShortcut();
}

void WKDockerConfigModule::load()
{
    m_loggingCheckBox->setChecked(ConfigSettings::isLoggingEnabled());
    m_shortcutLineEdit->setText(ConfigSettings::getPickShortcut());
    m_appsModel->refresh();
    m_removeSelectedButton->setEnabled(m_appsTableView->selectionModel()->hasSelection());
    updateButtonsState();
}

void WKDockerConfigModule::save()
{
    bool currentLoggingEnabled = m_loggingCheckBox->isChecked();
    QString currentShortcut = m_shortcutLineEdit->text().trimmed();
    
    // Validate shortcut: use default if empty
    if (currentShortcut.isEmpty()) {
        currentShortcut = DEFAULT_PickShortcut;
    }
    
    ConfigSettings::setGlobalLoggingEnabled(currentLoggingEnabled);
    ConfigSettings::setPickShortcut(currentShortcut);

    // Only send D-Bus signal if settings actually changed
    if (currentLoggingEnabled != m_originalLoggingEnabled || 
        currentShortcut != m_originalShortcut) {
        sendSettingsChangedSignal();
    }

    m_originalLoggingEnabled = currentLoggingEnabled;
    m_originalShortcut = currentShortcut;
}

void WKDockerConfigModule::defaults()
{
    m_loggingCheckBox->setChecked(true);
    m_shortcutLineEdit->setText(DEFAULT_PickShortcut);

    // Reset originals so Apply sends D-Bus signal with default values
    m_originalLoggingEnabled = true;
    m_originalShortcut = DEFAULT_PickShortcut;
}

void WKDockerConfigModule::onRemoveSelectedClicked()
{
    QModelIndexList selected = m_appsTableView->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;

    int result = QMessageBox::question(widget(), tr("Confirm Removal"), 
        tr("Remove the selected application from remembered list? "
        "This will delete its dock configuration but will not close the application."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (result == QMessageBox::Yes) {
        QSortFilterProxyModel *proxy = qobject_cast<QSortFilterProxyModel*>(m_appsTableView->model());
        if (!proxy) {
            qWarning() << "WKDocker KCM: Failed to cast model to proxy";
            return;
        }
        QModelIndexList sourceIndices;
        for (const QModelIndex &proxyIdx : selected) {
            sourceIndices.append(proxy->mapToSource(proxyIdx));
        }
        m_appsModel->deleteApps(sourceIndices);
        updateButtonsState();
        markAsChanged();
    }
}

void WKDockerConfigModule::onRemoveAllClicked()
{
    int count = m_appsModel->rowCount();
    if (count == 0)
        return;

    int result = QMessageBox::question(widget(), tr("Confirm Removal"), 
        tr("Remove ALL remembered applications from the list? "
        "This will delete all dock configurations but will not close any applications."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (result == QMessageBox::Yes) {
        while (m_appsModel->rowCount() > 0) {
            m_appsModel->deleteApp(0);
        }
        updateButtonsState();
        markAsChanged();
    }
}

void WKDockerConfigModule::updateButtonsState()
{
    m_removeAllButton->setEnabled(m_appsModel->rowCount() > 0);
}

void WKDockerConfigModule::sendSettingsChangedSignal()
{
    if (!m_dbusIface || !m_dbusIface->isValid()) {
        qWarning() << "WKDocker KCM: D-Bus interface to daemon is not valid";
        return;
    }

    bool loggingEnabled = m_loggingCheckBox->isChecked();
    QString shortcut = m_shortcutLineEdit->text().trimmed();

    // Use async call to avoid blocking the UI
    QDBusPendingCall asyncCall = m_dbusIface->asyncCall("settingsChanged", 
                                                        QVariant(loggingEnabled), 
                                                        QVariant(shortcut));

    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(asyncCall, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        if (watcher->isError()) {
            qWarning() << "WKDocker KCM: Failed to send settingsChanged to daemon:" 
                      << watcher->error().message();
        }
        // Note: watcher has 'this' as parent, so it's automatically deleted
        // when WKDockerConfigModule is destroyed.
    });
}
