/*
 *  Copyright (C) 2025 Bruce Anderson <bcom@andtru.org>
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

#include <QApplication>
#include <QFileDialog>
#include <QImageReader>
#include <QMessageBox>
#include <QPixmap>
#include <QTime>
#include <QTimer>

#include "trayitem.h"
#include "logging.h"
#include <QInputDialog>
#include <QLineEdit>
#include <QSettings>
#include <QtDBus/QDBusInterface>

TrayItem::TrayItem(int slotIndex, QString windowName, QString windowTitle, ConfigSettings *configFile, bool createGui) :
    m_configFile(configFile)
{
    m_customIcon = false;
    m_windowIconPath = QString();
    m_slotIndex = slotIndex;

    m_dockedAppName = windowName;
    m_windowTitle = windowTitle;

    updateTitle();

    // In unit tests we may want to avoid creating any GUI objects (QMenu, showing
    // the QSystemTrayIcon, dialogs, etc). The createGui flag lets tests request
    // a lightweight TrayItem that only manages state and configuration.
    if (createGui) {
        createContextMenu();

        // Ensure we have at least a default icon before showing the tray
        // icon. Some environments will refuse to show an icon without a
        // QIcon set which leads to the "No Icon set" warning and invisible
        // tray entry. Use the bundled app icon as a sensible default.
        setIcon(QIcon::fromTheme("view-conceal"));
        // Try showing the tray icon immediately; if the system tray isn't
        // available yet some desktop environments will ignore the show() call
        // and the icon will remain invisible. Retry a few times with a timer
        // so that slow panel startups still receive the icon.
        this->show();
        if (!QSystemTrayIcon::isSystemTrayAvailable()) {
            WKDocker::Logging::logWarn(QStringLiteral("System tray not available yet; scheduling retries for tray icon show"));
            m_showRetryCount = 0;
            m_showRetryTimer = new QTimer(this);
            m_showRetryTimer->setInterval(TRAY_SHOW_RETRY_INTERVAL_MS);
            connect(m_showRetryTimer, &QTimer::timeout, [this]() {
                ++m_showRetryCount;
                WKDocker::Logging::logInfo(QStringLiteral("Retrying tray show attempt %1").arg(m_showRetryCount));
                this->show();
                if (QSystemTrayIcon::isSystemTrayAvailable() || m_showRetryCount >= MAX_TRAY_SHOW_RETRIES) {
                    m_showRetryTimer->stop();
                    m_showRetryTimer->deleteLater();
                    m_showRetryTimer = nullptr;
                    if (QSystemTrayIcon::isSystemTrayAvailable())
                        WKDocker::Logging::logInfo(QStringLiteral("Tray icon visible after retries"));
                    else
                        WKDocker::Logging::logWarn(QStringLiteral("Giving up showing tray icon after retries"));
                }
            });
            m_showRetryTimer->start();
        } else {
            WKDocker::Logging::logInfo(QString("TrayItem shown for %1").arg(m_dockedAppName));
        }

        connect(this, &QSystemTrayIcon::activated, this, &TrayItem::toggleWindow);

        QString path;
        configFile->getConfigItem(CUSTOM_ICON_KEY, path);
        setCustomIcon(path);
    }
}

TrayItem::~TrayItem()
{
    // Only the main menu needs to be deleted. The rest of the menus and actions
    // are children of this menu and Qt will delete all children.
    delete m_contextMenu;
}

#if 0
TrayItemConfig TrayItem::readConfigGlobals()
{
    TrayItemConfig config;

    m_config.beginGroup("_GLOBAL_DEFAULTS");
      config.sCustomIcon           = m_config.value("CustomIcon",       DEFAULT_CustomIcon).toString();
      config.iBalloonTimeout       = m_config.value("BalloonTimeout",   DEFAULT_BalloonTimeout).toInt();
      config.opt[Sticky]           = m_config.value("Sticky",           DEFAULT_Sticky).toBool();
      config.opt[SkipPager]        = m_config.value("SkipPager",        DEFAULT_SkipPager).toBool();
      config.opt[SkipTaskbar]      = m_config.value("SkipTaskbar",      DEFAULT_SkipTaskbar).toBool();
      config.opt[IconifyMinimized] = m_config.value("IconifyMinimized", DEFAULT_IconifyMinimized).toBool();
      config.opt[LockToDesktop]    = m_config.value("LockToDesktop",    DEFAULT_LockToDesktop).toBool();
    m_config.endGroup();

    return config;
}
#endif

void TrayItem::saveSettingsGlobal()
{
    m_configFile->saveSettingsGlobal();
}

void TrayItem::saveSettingsApp()
{
    m_configFile->saveSettingsApp();
}

void TrayItem::setCustomIcon(QString path)
{
    // Пустой путь — сброс флага
    if (path.isEmpty()) {
        m_customIcon = false;
        return;
    }
    
    QPixmap customIcon;
    if (customIcon.load(path)) {
        m_customIcon = true;
        m_settings.sCustomIcon = path;
        setIcon(QIcon(customIcon));
    } else {
        // Файл не найден или битый — сброс
        m_customIcon = false;
        WKDocker::Logging::logWarn(QStringLiteral("setCustomIcon: file not found or invalid: %1").arg(path));
    }
}

void TrayItem::setWindowIconFromFile(QString iconPath, QString resourceClass)
{
    WKDocker::Logging::logInfo(QStringLiteral("setWindowIconFromFile called: iconPath='%1', resourceClass='%2', m_customIcon=%3")
        .arg(iconPath).arg(resourceClass).arg(m_customIcon));

    // Skip window icon if custom icon is set by user
    if (m_customIcon) {
        WKDocker::Logging::logInfo(QStringLiteral("setWindowIconFromFile: SKIP - m_customIcon is true, user manually set icon"));
        return;
    }

    m_windowIconPath = resourceClass;

    // First try: load from file (actual window icon)
    if (!iconPath.isEmpty()) {
        QPixmap pixmap;
        if (pixmap.load(iconPath)) {
            setIcon(QIcon(pixmap));
            WKDocker::Logging::logInfo(QStringLiteral("Icon loaded from file: %1").arg(iconPath));
            return;
        }
    }

    // Second try: fallback to theme icon with smart variations
    QStringList iconVariants;
    if (!resourceClass.isEmpty()) {
        // Generate variations of the resourceClass
        iconVariants.append(resourceClass);
        iconVariants.append(resourceClass.toLower());
        iconVariants.append(resourceClass.toLower().replace("-", ""));
        iconVariants.append(resourceClass.toLower().replace("_", ""));

        // Extract first word (e.g., "Thorium" from "Thorium-browser")
        int dashPos = resourceClass.indexOf('-');
        int underscorePos = resourceClass.indexOf('_');
        int sepPos = (dashPos > 0 && underscorePos > 0) ? qMin(dashPos, underscorePos) :
                     (dashPos > 0 ? dashPos : underscorePos);
        if (sepPos > 0) {
            iconVariants.append(resourceClass.left(sepPos).toLower());
        }

        // Remove version numbers (e.g., "chrome-121" -> "chrome")
        // Simple approach: find -NUMBER at the end and remove it
        int versionPos = resourceClass.lastIndexOf('-');
        if (versionPos > 0) {
            QString afterDash = resourceClass.mid(versionPos + 1);
            bool isNumber = true;
            for (int i = 0; i < afterDash.length(); ++i) {
                if (!afterDash[i].isDigit()) {
                    isNumber = false;
                    break;
                }
            }
            if (isNumber) {
                iconVariants.append(resourceClass.left(versionPos).toLower());
            }
        }
    }

    // Try all icon variants with logging
    for (const QString &variant : iconVariants) {
        WKDocker::Logging::logInfo(QStringLiteral("Trying theme icon: %1").arg(variant));
        QIcon icon = QIcon::fromTheme(variant);
        if (!icon.isNull()) {
            setIcon(icon);
            WKDocker::Logging::logInfo(QStringLiteral("Icon found in theme: %1").arg(variant));
            return;
        }
    }

    // Final fallback: WKDocker app icon
    WKDocker::Logging::logInfo(QStringLiteral("No theme icon found, using WKDocker fallback icon"));
    setIcon(QIcon::fromTheme("view-conceal"));
}

void TrayItem::resetIcon()
{
    // Стираем настройку с пользовательской иконкой навсегда
    m_settings.sCustomIcon = QString();
    m_configFile->setConfigItem(CUSTOM_ICON_KEY, QString());
    m_configFile->saveSettingsApp();
    
    // Сбрасываем флаг
    m_customIcon = false;
    
    // Пытаемся установить иконку окна или фолбек
    setWindowIconFromFile(QString(), m_windowIconPath);
}

void TrayItem::selectCustomIcon(bool value)
{
    Q_UNUSED(value);

    QStringList types;
    QString supportedTypes;
    QString path;

    Q_FOREACH(QByteArray type, QImageReader::supportedImageFormats()) {
        types << QString(type);
    }
    if (types.isEmpty()) {
        supportedTypes = "All Files (*.*)";
    } else {
        supportedTypes = QString("Images (*.%1);;All Files (*.*)").arg(types.join(" *."));
    }

    path = QFileDialog::getOpenFileName(0, tr("Select Icon"), QDir::homePath(), supportedTypes);

    if (!path.isEmpty()) {
        setCustomIcon(path);
        m_configFile->setConfigItem(CUSTOM_ICON_KEY, path);
    }
}

void TrayItem::setSkipTaskbar(bool value)
{
    m_actionSkipTaskbar->setChecked(value);
    m_configFile->setConfigItem(SKIP_TASKBAR_KEY, value);
    emit(updateConfiguration(m_slotIndex));
}

void TrayItem::setSkipPager(bool value)
{
    m_actionSkipPager->setChecked(value);
    m_configFile->setConfigItem(SKIP_PAGER_KEY, value);
    emit(updateConfiguration(m_slotIndex));
}

void TrayItem::setSticky(bool value)
{
    m_actionSticky->setChecked(value);
    m_configFile->setConfigItem(STICKY_KEY, value);
    emit(updateConfiguration(m_slotIndex));
}

void TrayItem::setIconifyMinimized(bool value)
{
    m_actionIconifyMinimized->setChecked(value);
    m_configFile->setConfigItem(ICONIFY_IF_MINIMIZED_KEY, value);
    emit(updateConfiguration(m_slotIndex));
}

void TrayItem::setLockToDesktop(bool value)
{
    m_actionLockToDesktop->setChecked(value);
    m_configFile->setConfigItem(LOCK_TO_DESKTOP_KEY, value);
    emit(updateConfiguration(m_slotIndex));
}

void TrayItem::setBalloonOnTitleChange(bool value)
{
    m_actionBalloonOnTitleChange->setChecked(value);
    m_configFile->setConfigItem(BALLOON_TITLE_CHANGE_KEY, value);
    // Don't need to update parent configuration because
    // this only affects the tray icon
}

void TrayItem::toggleWindow()
{
    emit(toggleHideShow(m_slotIndex));
}

void TrayItem::doUndock()
{
    emit(doUndock(m_slotIndex));
}

/*
 * Update the title in the tooltip.
 */
void TrayItem::updateTitle()
{
    setToolTip(QString("%1 [%2]").arg(m_windowTitle).arg(m_dockedAppName));
    bool balloonOnTitleChange;
    m_configFile->getConfigItem(BALLOON_TITLE_CHANGE_KEY, balloonOnTitleChange);
    if (balloonOnTitleChange) {
        showMessage(m_dockedAppName, m_windowTitle, QSystemTrayIcon::Information, 4000);
    }
}

void TrayItem::createContextMenu()
{
    bool boolVal;
    int intVal;
    QString stringVal;

    m_contextMenu = new QMenu();

    m_contextMenu->addAction(QIcon::fromTheme("help-about"), tr("About %1").arg(qApp->applicationName()), this, SIGNAL(about()));
    m_contextMenu->addSeparator();

    // Options menu
    m_optionsMenu = new QMenu(tr("Options"), m_contextMenu);
    m_optionsMenu-> setIcon(QIcon::fromTheme("configure"));

    m_actionSetIcon = new QAction(tr("Set icon..."), m_optionsMenu);
    connect(m_actionSetIcon, SIGNAL(triggered(bool)), this, SLOT(selectCustomIcon(bool)));
    m_optionsMenu->addAction(m_actionSetIcon);
    m_optionsMenu->addSeparator();
    QAction *m_actionResetIcon = new QAction(tr("Reset icon"), m_optionsMenu);
    connect(m_actionResetIcon, SIGNAL(triggered()), this, SLOT(resetIcon()));
    m_optionsMenu->addAction(m_actionResetIcon);

    m_actionSkipTaskbar = new QAction(tr("Skip taskbar"), m_optionsMenu);
    m_actionSkipTaskbar->setCheckable(true);
    m_configFile->getConfigItem(SKIP_TASKBAR_KEY, boolVal);
    m_actionSkipTaskbar->setChecked(boolVal);
    connect(m_actionSkipTaskbar, SIGNAL(triggered(bool)), this, SLOT(setSkipTaskbar(bool)));
    m_optionsMenu->addAction(m_actionSkipTaskbar);

    m_actionSkipPager = new QAction(tr("Skip pager"), m_optionsMenu);
    m_actionSkipPager->setCheckable(true);
    m_configFile->getConfigItem(SKIP_PAGER_KEY, boolVal);
    m_actionSkipPager->setChecked(boolVal);
    connect(m_actionSkipPager, SIGNAL(triggered(bool)), this, SLOT(setSkipPager(bool)));
    m_optionsMenu->addAction(m_actionSkipPager);

    m_actionSticky = new QAction(tr("Sticky"), m_optionsMenu);
    m_actionSticky->setCheckable(true);
    m_configFile->getConfigItem(STICKY_KEY, boolVal);
    m_actionSticky->setChecked(boolVal);
    connect(m_actionSticky, SIGNAL(triggered(bool)), this, SLOT(setSticky(bool)));
    m_optionsMenu->addAction(m_actionSticky);

    m_actionIconifyMinimized = new QAction(tr("Iconify when minimized"), m_optionsMenu);
    m_actionIconifyMinimized->setCheckable(true);
    m_configFile->getConfigItem(ICONIFY_IF_MINIMIZED_KEY, boolVal);
    m_actionIconifyMinimized->setChecked(boolVal);
    connect(m_actionIconifyMinimized, SIGNAL(triggered(bool)), this, SLOT(setIconifyMinimized(bool)));
    m_optionsMenu->addAction(m_actionIconifyMinimized);

    m_actionLockToDesktop = new QAction(tr("Lock to desktop"), m_optionsMenu);
    m_actionLockToDesktop->setCheckable(true);
    m_configFile->getConfigItem(LOCK_TO_DESKTOP_KEY, boolVal);
    m_actionLockToDesktop->setChecked(boolVal);
    connect(m_actionLockToDesktop, SIGNAL(toggled(bool)), this, SLOT(setLockToDesktop(bool)));
    m_optionsMenu->addAction(m_actionLockToDesktop);

    m_actionBalloonOnTitleChange = new QAction(tr("Balloon on title changes"), m_optionsMenu);
    m_actionBalloonOnTitleChange->setCheckable(true);
    m_configFile->getConfigItem(BALLOON_TITLE_CHANGE_KEY, boolVal);
    m_actionBalloonOnTitleChange->setChecked(boolVal);
    connect(m_actionBalloonOnTitleChange, SIGNAL(triggered(bool)), this, SLOT(setBalloonOnTitleChange(bool)));
    m_optionsMenu->addAction(m_actionBalloonOnTitleChange);
    
    // Auto dock on launch option
    QAction *m_actionAutoDock = new QAction(tr("Auto dock on launch"), m_optionsMenu);
    m_actionAutoDock->setCheckable(true);
    m_configFile->getConfigItem(AUTODOCK_KEY, boolVal);
    m_actionAutoDock->setChecked(boolVal);
    connect(m_actionAutoDock, &QAction::toggled, [this](bool value){
        m_configFile->setConfigItem(AUTODOCK_KEY, value);
        m_configFile->saveSettingsApp();
        emit(updateConfiguration(m_slotIndex));
    });
    m_optionsMenu->addAction(m_actionAutoDock);
    
    m_contextMenu->addMenu(m_optionsMenu);

    // Add menu item to set the global pick shortcut
    m_actionSetPickShortcut = new QAction(tr("Set pick shortcut..."), m_contextMenu);
    connect(m_actionSetPickShortcut, &QAction::triggered, [this]() {
        bool ok;
        QString text = QInputDialog::getText(nullptr, tr("Set Pick Shortcut"), tr("Shortcut (e.g. Meta+Shift+P):"), QLineEdit::Normal, QString(), &ok);
        if (ok && !text.isEmpty()) {
            // Persist to system-wide settings (so daemon can read it)
            QSettings settings;
            settings.setValue("Global/PickShortcut", text);

            // Also inform the daemon via DBus so it can update immediately
            QDBusInterface iface("org.andtru.wkdocker", "/docker", "org.andtru.wkdocker.DockerDaemon");
            if (iface.isValid()) {
                iface.call("setGlobalPickShortcut", text);
            }
        }
    });
    m_contextMenu->addAction(m_actionSetPickShortcut);

    // Save settings menu
    m_optionsMenu->addSeparator();
    m_defaultsMenu = new QMenu(tr("Save settings"), m_optionsMenu);
    m_defaultsMenu-> setIcon(QIcon::fromTheme("document-save"));

    m_actionSaveSettingsApp = new QAction(tr("%1 only").arg(m_dockedAppName), m_defaultsMenu);
    connect(m_actionSaveSettingsApp, SIGNAL(triggered()), this, SLOT(saveSettingsApp()));
    m_defaultsMenu->addAction(m_actionSaveSettingsApp);

    m_actionSaveSettingsGlobal = new QAction(tr("Global (all new)"), m_defaultsMenu);
    connect(m_actionSaveSettingsGlobal, SIGNAL(triggered()), this, SLOT(saveSettingsGlobal()));
    m_defaultsMenu->addAction(m_actionSaveSettingsGlobal);
    connect(m_actionSaveSettingsApp, SIGNAL(triggered()), this, SLOT(saveSettingsApp()));

    m_optionsMenu->addMenu(m_defaultsMenu);

    m_contextMenu->addAction(tr("Undock All"), this, SIGNAL(doUndockAll()));
    m_contextMenu->addSeparator();

    m_contextMenu->addAction(tr("Undock"), this, SLOT(doUndock()));
    m_contextMenu->addAction(QIcon::fromTheme("window-close"), tr("Close"), this, SLOT(closeWindow()));

    setContextMenu(m_contextMenu);
}

void TrayItem::changeWindowTitle(QString newTitle)
{
    m_windowTitle = newTitle;
    updateTitle();
}

void TrayItem::closeWindow()
{
    emit(closeWindow(m_slotIndex));
}
