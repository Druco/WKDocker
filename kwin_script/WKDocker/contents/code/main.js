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

/* These constants must match those defined in 'constants.h'
   in the applet directory
*/
const NUM_SLOTS = 10;
const ALREADY_DOCKED = -1;
const SLOTS_FULL = -2;
const NOT_NORMAL_WINDOW = -3;

/* These constants must match the values in the Command enum as
   defined in 'dockerdaemon.h' in the applet source code.
*/
const NO_COMMAND          = 0;
const TOGGLE_WINDOW_STATE = 4001;
const UNDOCK_WINDOW       = 4002;
const UNDOCK_ALL          = 4003;
const CLOSE_WINDOW        = 4004;
const SETUP_AVAILABLE     = 4005;

const DBUS_SERVICE   = "org.andtru.wkdocker";
const DBUS_PATH      = "/docker";
const DBUS_INTERFACE = "org.andtru.wkdocker.DockerDaemon";

/* One entry per slot: null when the slot is free, otherwise an object
   holding the KWin window, its settings and the signal handlers we
   connected (so they can be disconnected again on undock).
*/
var slots = [];
for (var s = 0; s < NUM_SLOTS; ++s) {
    slots.push(null);
}

function slotOf(window)
{
    for (var i = 0; i < NUM_SLOTS; ++i) {
        if (slots[i] !== null && slots[i].window === window) {
            return i;
        }
    }
    return -1;
}

function isOnCurrentDesktop(window)
{
    if (window.onAllDesktops) {
        return true;
    }
    var current = workspace.currentDesktop;
    var desktops = window.desktops;
    for (var i = 0; i < desktops.length; ++i) {
        if (desktops[i].id === current.id) {
            return true;
        }
    }
    return false;
}

/* Hide/show the window in the taskbar and task switcher according
   to whether it is currently iconified to the tray.
*/
function applyVisibility(slot)
{
    var w = slot.window;
    if (w.minimized && slot.iconified) {
        w.skipTaskbar = true;
        w.skipSwitcher = true;
    } else {
        w.skipTaskbar = slot.skipTaskbar;
        w.skipSwitcher = slot.skipPager;
    }
}

/* dockerCommandAvailable requests a command from the applet.
   The only way for the applet to poke a KWin script asynchronously
   is by invoking a (keyless) global shortcut, which cannot carry
   parameters. So the applet invokes this shortcut and the script then
   asks for the actual command. The daemon also reports how many
   commands are still queued so that none are lost if shortcut
   invocations get coalesced.
*/
function dockerCommandAvailable()
{
    callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "requestCommand", function(slotIndex, command, pending) {
        processCommand(slotIndex, command);
        if (pending > 0) {
            dockerCommandAvailable();
        }
    });
}

function processCommand(slotIndex, command)
{
    switch (command) {
    case TOGGLE_WINDOW_STATE:
        toggleWindowState(slotIndex);
        break;
    case UNDOCK_WINDOW:
        undockWindow(slotIndex);
        break;
    case UNDOCK_ALL:
        undockAll();
        break;
    case CLOSE_WINDOW:
        closeWindow(slotIndex);
        break;
    case SETUP_AVAILABLE:
        getAvailableSetup(slotIndex);
        break;
    case NO_COMMAND:
    default:
        break;
    }
}

function validSlot(slotIndex)
{
    return slotIndex >= 0 && slotIndex < NUM_SLOTS && slots[slotIndex] !== null;
}

/* Called after the user clicks on the icon in the system tray.
   Activates the window when it isn't active/visible; iconifies it
   back to the system tray when it is.
*/
function toggleWindowState(slotIndex)
{
    if (!validSlot(slotIndex)) {
        return;
    }
    var slot = slots[slotIndex];
    var w = slot.window;

    // Topmost visible normal window on the current desktop
    var topWindow = null;
    var order = workspace.stackingOrder;
    for (var i = order.length - 1; i >= 0; --i) {
        var c = order[i];
        if (c.normalWindow && !c.minimized && isOnCurrentDesktop(c)) {
            topWindow = c;
            break;
        }
    }

    var visibleHere = !w.minimized && isOnCurrentDesktop(w);

    if (visibleHere && (w === workspace.activeWindow || w === topWindow)) {
        // Visible and on top: send it to the tray
        slot.iconified = true;
        w.minimized = true;
        applyVisibility(slot);
        return;
    }

    if (!isOnCurrentDesktop(w)) {
        if (slot.lockToDesktop) {
            // Switch to the desktop the window lives on
            if (w.desktops.length > 0) {
                workspace.currentDesktop = w.desktops[0];
            }
        } else {
            // Bring the window to the current desktop
            w.desktops = [workspace.currentDesktop];
        }
    }

    slot.iconified = false;
    w.minimized = false;
    applyVisibility(slot);
    workspace.activeWindow = w;
}

function disconnectSlot(slot)
{
    try {
        slot.window.minimizedChanged.disconnect(slot.onMinimized);
        slot.window.captionChanged.disconnect(slot.onCaption);
    } catch (e) {
        // Window may already be gone
    }
}

/* Remove a window from our control and restore it to the desktop. */
function undockWindow(slotIndex)
{
    if (!validSlot(slotIndex)) {
        return;
    }
    var slot = slots[slotIndex];
    slots[slotIndex] = null;
    disconnectSlot(slot);

    var w = slot.window;
    w.skipTaskbar = false;
    w.skipSwitcher = false;
    w.minimized = false;
}

function undockAll()
{
    for (var i = 0; i < NUM_SLOTS; ++i) {
        undockWindow(i);
    }
}

/* Fetch this window's settings from the daemon and apply them. */
function getAvailableSetup(slotIndex)
{
    if (!validSlot(slotIndex)) {
        return;
    }
    callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "requestSetup", slotIndex,
               function(a, skipPager, skipTaskbar, iconifyIfMinimized, lockToDesktop, sticky) {
        if (!validSlot(a)) {
            return;
        }
        var slot = slots[a];
        slot.skipPager = skipPager;
        slot.skipTaskbar = skipTaskbar;
        slot.iconifyIfMinimized = iconifyIfMinimized;
        slot.lockToDesktop = lockToDesktop;
        slot.window.onAllDesktops = sticky;

        if (!slot.initialized) {
            // First setup after docking: send the window to the tray
            slot.initialized = true;
            slot.iconified = true;
            slot.window.minimized = true;
        }
        applyVisibility(slot);
    });
}

/* Bound to the user's hotkey: dock the currently active window. */
function pickWindow()
{
    var w = workspace.activeWindow;
    if (!w) {
        return;
    }

    if (slotOf(w) >= 0) {
        callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "addNewWindow", ALREADY_DOCKED, w.resourceClass, "", "");
        return;
    }

    if (!w.normalWindow) {
        callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "addNewWindow", NOT_NORMAL_WINDOW, w.resourceClass, "", "");
        return;
    }

    for (var i = 0; i < NUM_SLOTS; ++i) {
        if (slots[i] === null) {
            var slot = {
                window: w,
                initialized: false,
                iconified: false,
                skipPager: false,
                skipTaskbar: false,
                iconifyIfMinimized: true,
                lockToDesktop: true
            };

            // Closures carry the window, so we always look up its
            // *current* slot rather than the one it was docked in.
            slot.onMinimized = function() { onMinimizedChanged(w); };
            slot.onCaption = function() { onCaptionChanged(w); };
            w.minimizedChanged.connect(slot.onMinimized);
            w.captionChanged.connect(slot.onCaption);

            slots[i] = slot;
            callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "addNewWindow", i, w.resourceClass, w.caption, w.desktopFileName || "");
            return;
        }
    }

    callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "addNewWindow", SLOTS_FULL, w.resourceClass, "", "");
}

/* The user minimized/restored a docked window by other means (title bar,
   taskbar, etc.). Honour the "Iconify when minimized" option.
*/
function onMinimizedChanged(w)
{
    var i = slotOf(w);
    if (i < 0) {
        return;
    }
    var slot = slots[i];
    if (w.minimized) {
        if (slot.iconifyIfMinimized) {
            slot.iconified = true;
        }
    } else {
        slot.iconified = false;
    }
    applyVisibility(slot);
}

function onCaptionChanged(w)
{
    var i = slotOf(w);
    if (i >= 0) {
        callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "onCaptionChanged", i, w.caption);
    }
}

function onWindowRemoved(w)
{
    var i = slotOf(w);
    if (i < 0) {
        return;
    }
    var slot = slots[i];
    slots[i] = null;
    disconnectSlot(slot);
    callDBus(DBUS_SERVICE, DBUS_PATH, DBUS_INTERFACE, "onClientClosed", i);
}

function closeWindow(slotIndex)
{
    if (validSlot(slotIndex)) {
        slots[slotIndex].window.closeWindow();
    }
}

workspace.windowRemoved.connect(onWindowRemoved);

registerShortcut("dockerPickWindow", "dockerPickWindow", "Meta+Shift+P", pickWindow);
registerShortcut("dockerCommandAvailable", "dockerCommandAvailable", "", dockerCommandAvailable);
