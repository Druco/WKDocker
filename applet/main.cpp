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

#include <QApplication>
#include "dockerdaemon.h"
#include "constants.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Ensure application-level icon is set so desktop environments can pick it up
    app.setWindowIcon(QIcon::fromTheme("view-conceal"));

    app.setOrganizationName(Constants::ORG_NAME);
    app.setOrganizationDomain(Constants::DOM_NAME);
    app.setApplicationName(Constants::APP_NAME);
    app.setApplicationVersion(Constants::APP_VERSION);

    DockerDaemon d;

    app.setQuitOnLastWindowClosed(false);

    return app.exec();
}
