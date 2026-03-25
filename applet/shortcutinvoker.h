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

#ifndef SHORTCUTINVOKER_H
#define SHORTCUTINVOKER_H

#include <QString>

class ShortcutInvokerInterface
{
public:
    virtual ~ShortcutInvokerInterface() = default;
    virtual bool isValid() const = 0;
    virtual void invokeShortcut(const QString &shortcutName) = 0;
};

#endif // SHORTCUTINVOKER_H
