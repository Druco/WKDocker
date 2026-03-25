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

#include "constants.h"

const QString Constants::APP_NAME    = "WKDocker";
const QString Constants::ORG_NAME    = "org.andtru";
const QString Constants::DOM_NAME    = "andtru.org";
const QString Constants::WEBSITE     = "https://github.com/erfea/WKDocker";
const QString Constants::APP_VERSION = "1.0";
const QString Constants::ABOUT_MESSAGE = QString(
    "%1 %2\n\n"
    "Fork maintainer: Eduard Litovskikh <erfea.tux@gmail.com>\n"
    "Original author: Bruce Anderson <bcom@andtru.org>\n\n"
    "Website: %3\n"
    "Source: https://github.com/erfea/WKDocker"
).arg(Constants::APP_NAME).arg(Constants::APP_VERSION).arg(Constants::WEBSITE);
const QStringList Constants::SYSTEM_GROUPS = {"_GLOBAL_DEFAULTS", "Global"};
