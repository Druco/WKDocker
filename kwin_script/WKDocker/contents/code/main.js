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

/* These four constants must match those defined in 'constants.h'
   in the applet directory
*/
const NUM_SLOTS = 10;
const ALREADY_DOCKED = -1;
const SLOTS_FULL = -2;
const NOT_NORMAL_WINDOW = -3;

// Helper: convert window icon to base64 PNG
function iconToBase64(iconData) {
    if (!iconData || iconData.length === 0) {
        console.log("WKDocker: iconToBase64 - iconData is EMPTY!");
        return "";
    }
    console.log("WKDocker: iconToBase64 - iconData length=" + iconData.length);
    var binary = "";
    for (var i = 0; i < iconData.length; i++) {
        binary += String.fromCharCode(iconData[i]);
    }
    return btoa(binary);
}

/* These constants must match the values in the Command enum as
   defined in 'dockerdaemon.h' in the applet source code.
*/
const TOGGLE_WINDOW_STATE = 4001;
const UNDOCK_WINDOW       = 4002;
const UNDOCK_ALL          = 4003;
const CLOSE_WINDOW        = 4004;
const SETUP_AVAILABLE     = 4005;
const RESCAN_WINDOWS      = 4006;

var clientList = [{}, {}, {}, {}, {}, {}, {}, {}, {}, {}];
var clientValid = [false, false, false, false, false, false, false, false, false, false];
var currentClientIndex = -1;
var returnval = "default";
var q1 = 0;

/* dockerCommandAvailable requests a command from the applet.
   In a perfect world, the applet could just send a command
   to the kwin script but it appears that the only way to
   send an asynchronous message to a kwin script is by using
   simulated hotkey command on the DBus and even then, it
   can only send the hotkey without any parameters.

   In order to avoid requiring a dozen different hotkeys
   defined (which would never be used by a user directly),
   only one was defined which tells the kwin script that
   a command is available and it can then request the
   actual command along with any necessary parameters
   via DBus calls.
*/
function dockerCommandAvailable()
{
    callDBus("org.andtru.wkdocker",
             "/docker",
             "org.andtru.wkdocker.DockerDaemon",
             "requestCommand",
             function(slotIndex, command) {processCommand(slotIndex, command);}
            );
}

/* Process the command received from the applet */
function processCommand(slotIndex, command)
{
    currentClientIndex = slotIndex;
    switch (command) {
    case TOGGLE_WINDOW_STATE:
        toggleWindowState(slotIndex, command);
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
    case RESCAN_WINDOWS:
        rescanWindows();
        break;
   }
}

/* Rescan all existing windows and attempt to auto-dock any that match saved configuration.
   Note: maybeAutoDock already has idempotence guard (checks clientList before docking),
   so this is safe to call even when windows were previously docked in a prior session.
*/
function rescanWindows()
{
    for (var i = workspace.stackingOrder.length - 1; i >= 0; --i) {
        maybeAutoDock(workspace.stackingOrder[i]);
    }
}
    
/* Called (eventually) after the user clicks on the icon in the
   system tray. Activates the window and brings it to the top
   when it isn't. If the window is active and on top, it
   iconifies it back to the system tray.
*/
function toggleWindowState(slotIndex)
{
    var currentDesktop = workspace.currentDesktop;

    if (slotIndex < 0 || !clientValid[slotIndex]) {
        return;
    }

    var activeClient = clientList[slotIndex]["WindowID"];

    // If the tracked window is the currently active/focused window, on the
    // current desktop (or onAllDesktops) and not minimized, then minimize it.
    // This is more reliable than relying on workspace.stackingOrder.
    if (workspace.activeWindow == activeClient &&
        (activeClient.onAllDesktops || activeClient.desktops[0] == currentDesktop) &&
        activeClient.minimized == false) {
        activeClient.minimized = true;
        clientList[slotIndex]["Minimized"] = true;
        activeClient.skipTaskbar = true;
        activeClient.skipSwitcher = true;

    // If window is visible on current desktop but not active, make it active
    } else if ((activeClient.onAllDesktops || activeClient.desktops[0] == currentDesktop) && !activeClient.minimized) {
        workspace.activeWindow = activeClient;
        activeClient.skipTaskbar = clientList[slotIndex]["SkipTaskBar"];
        activeClient.skipSwitcher = clientList[slotIndex]["SkipPager"];
    // Otherwise it is on another desktop, so make it active and either move it
    // to the current desktop (LockToDesktop == false) or switch to the desktop it is on
    } else {
        if (clientList[slotIndex]["LockToDesktop"]){
            if (!activeClient.onAllDesktops && activeClient.moveable) {
                workspace.currentDesktop = activeClient.desktops[0];
            }
        } else if (!activeClient.onAllDesktops){
            activeClient.desktops[0] = currentDesktop;
        }

        activeClient.minimized = false;
        clientList[slotIndex]["Minimized"] = false;
        workspace.activeWindow = activeClient;
        activeClient.skipTaskbar = clientList[slotIndex]["SkipTaskBar"];
        activeClient.skipSwitcher = clientList[slotIndex]["SkipPager"];
    }
}

/* Called when the user selects "Undock Window" from the context
   menu of the system tray icon. Removes the window from control
   of the application and if currently iconified, it restores
   the window to the desktop.
*/
function undockWindow(slotIndex)
{
    if (clientValid[slotIndex] == true) {
        var activeClient = clientList[slotIndex]["WindowID"];

        activeClient.minimized = false;
        clientList[slotIndex]["Minimized"] = false;
        activeClient.skipTaskbar = false;
        activeClient.skipSwitcher = false;
        clientList[slotIndex] = {};
        clientValid[slotIndex] = false;
    }
}

/* When commanded by the applet, requests the current setup
   and stores it to local storage.
*/
function getAvailableSetup(slotIndex)
{
    callDBus("org.andtru.wkdocker",
             "/docker",
             "org.andtru.wkdocker.DockerDaemon",
             "requestSetup",
             slotIndex,
             function(a,b,c,d,e,f) {var ws = clientList[a];
                                       // First-time initialization stores defaults and iconifies
                                       if (ws["Initialized"] == false) {
                                           ws["SkipPager"] = b;
                                           ws["SkipTaskBar"] = c;
                                           ws["IconifyIfMinimized"] = d;
                                           ws["LockToDesktop"] = e;
                                           ws["Sticky"] = f;
                                           ws["Initialized"] = true;
                                           if (ws["WindowID"]) ws["WindowID"].minimized = true;
                                       } else {
                                           // Store to local setup vars
                                           ws["SkipPager"] = b;
                                           ws["SkipTaskBar"] = c;
                                           ws["IconifyIfMinimized"] = d;
                                           ws["LockToDesktop"] = e;
                                           ws["Sticky"] = f;

                                           // Activate those that should be done immediately
                                           // but only if not minimized
                                           if (ws["WindowID"] && !ws["WindowID"].minimized) {
                                               ws["WindowID"].skipSwitcher = b;
                                               ws["WindowID"].skipTaskbar = c;
                                           }
                                           if (ws["WindowID"]) ws["WindowID"].onAllDesktops = f;
                                       }
                          }
              )
}
             
/* This is the only function directly tied to a hotkey that will actually
   have a keyboard shortcut assigned to it. pickWindow() selects the
   currently active window and adds it to the docker system, notifying the
   applet that a new window has been added and sets up local storage.
*/   
function pickWindow()
{
    var selectedWindow = workspace.activeWindow;

    if (!selectedWindow)
        return;

    // Debug: log when pickWindow is invoked (helps troubleshoot shortcut issues)
    try { console.log("WKDocker: pickWindow invoked"); } catch (e) {}

    // Check to make sure the window hasn't already been docked
    for (var i = 0; i < NUM_SLOTS; ++i) {
        if (clientValid[i] == true && clientList[i]["WindowID"] == selectedWindow) {
            callDBus("org.andtru.wkdocker", 
                     "/docker", 
                     "org.andtru.wkdocker.DockerDaemon", 
                     "addNewWindow", ALREADY_DOCKED, selectedWindow.resourceClass, "Error");
            return;
        }
    }

    if (!selectedWindow.normalWindow) {
        callDBus("org.andtru.wkdocker", 
                 "/docker", 
                 "org.andtru.wkdocker.DockerDaemon", 
                 "addNewWindow", NOT_NORMAL_WINDOW, selectedWindow.resourceClass, "Error");
        return;
    }
        
    // put the selected window into the first empty slot
    for (var i = 0; i < NUM_SLOTS; ++i) {
        if (clientValid[i] == false) {
            dockWindow(selectedWindow, true);
            return;
        }
    }
    // There wasn't an empty slot so notify the companion app
    callDBus("org.andtru.wkdocker", 
             "/docker", 
             "org.andtru.wkdocker.DockerDaemon", 
             "addNewWindow", SLOTS_FULL, selectedWindow.resourceClass, selectedWindow.caption || "");
}

function dockWindow(selectedWindow, reportErrors)
{
    for (var i = 0; i < NUM_SLOTS; ++i) {
        if (clientValid[i] == false) {
            currentClientIndex = i;
            clientList[i] = {};
            clientList[i]["WindowID"] = selectedWindow;
            clientList[i]["Initialized"] = false;

            clientValid[i] = true;

            callDBus("org.andtru.wkdocker",
                     "/docker",
                     "org.andtru.wkdocker.DockerDaemon",
                     "addNewWindow", currentClientIndex,
                                     clientList[i]["WindowID"].resourceClass,
                                     clientList[i]["WindowID"].caption);

            // Send the window icon to the daemon
            // Note: KWin scripting API doesn't provide direct access to window icon bytes.
            // On X11, iconData could work but requires additional native code.
            // On Wayland, there's no protocol to get window-specific icons (like favicons).
            // The daemon will try to get icon from theme using resourceClass.
            callDBus("org.andtru.wkdocker",
                     "/docker",
                     "org.andtru.wkdocker.DockerDaemon",
                     "setWindowIconFromWindow", currentClientIndex,
                     clientList[i]["WindowID"].resourceClass);

            selectedWindow.minimizedChanged.connect(onMinimize);

            switch(i) {
            case 0:
                selectedWindow.closed.connect(onClose0);
                selectedWindow.captionChanged.connect(onCaptionChanged0);
                break;
            case 1:
                selectedWindow.closed.connect(onClose1);
                selectedWindow.captionChanged.connect(onCaptionChanged1);
                break;
            case 2:
                selectedWindow.closed.connect(onClose2);
                selectedWindow.captionChanged.connect(onCaptionChanged2);
                break;
            case 3:
                selectedWindow.closed.connect(onClose3);
                selectedWindow.captionChanged.connect(onCaptionChanged3);
                break;
            case 4:
                selectedWindow.closed.connect(onClose4);
                selectedWindow.captionChanged.connect(onCaptionChanged4);
                break;
            case 5:
                selectedWindow.closed.connect(onClose5);
                selectedWindow.captionChanged.connect(onCaptionChanged5);
                break;
            case 6:
                selectedWindow.closed.connect(onClose6);
                selectedWindow.captionChanged.connect(onCaptionChanged6);
                break;
            case 7:
                selectedWindow.closed.connect(onClose7);
                selectedWindow.captionChanged.connect(onCaptionChanged7);
                break;
            case 8:
                selectedWindow.closed.connect(onClose8);
                selectedWindow.captionChanged.connect(onCaptionChanged8);
                break;
            case 9:
                selectedWindow.closed.connect(onClose9);
                selectedWindow.captionChanged.connect(onCaptionChanged9);
                break;
            }
            return;
        }
    }
    if (reportErrors)
        callDBus("org.andtru.wkdocker",
                 "/docker",
                 "org.andtru.wkdocker.DockerDaemon",
                 "addNewWindow", SLOTS_FULL, selectedWindow.resourceClass, selectedWindow.caption || "");
}

function maybeAutoDock(win)
{
    if (!win) return;
    if (!win.normalWindow) return;
    if (!win.managed) return;
    if (win.deleted) return;
    // transient/ splash filtering if available
    if (win.transient) return;

    // Idempotence guard: skip if already docked
    for (var i = 0; i < NUM_SLOTS; ++i) {
        if (clientValid[i] && clientList[i]["WindowID"] === win) {
            return;
        }
    }

    var appKey = win.resourceClass;
    var winCaption = win.caption || "";
    
    callDBus("org.andtru.wkdocker",
             "/docker",
             "org.andtru.wkdocker.DockerDaemon",
             "shouldAutoDock", appKey, winCaption,
             function(enabled) {
                 if (enabled) {
                     // don't report errors when auto-docking
                     dockWindow(win, false);
                 }
             }
            );
}

/* Callback initiated when a user manually minimizes a window from the
   title bar. The applet is notified which allows the Iconify on Minimize
   functionality.
*/
function onMinimize()
{
    //Find if one of our windows has changed
    for (var i=0; i<NUM_SLOTS; ++i) {
        var testWindow = clientList[i]["WindowID"];
        if (clientValid[i] && testWindow && testWindow.minimized != clientList[i]["Minimized"]) {
            clientList[i]["Minimized"] = testWindow.minimized;
            if (testWindow.minimized == true) {
                testWindow.skipTaskbar = true;
                testWindow.skipSwitcher = true;
            } else {
                testWindow.skipTaskbar = clientList[i]["SkipTaskBar"];
                testWindow.skipPager = clientList[i]["SkipPager"];
            }
        }
    }
}

/* Callbacks initiated when a user manually closes a window from the
   title bar. The applet is notified, so that the window can be
   removed from applet control.

   Multiple functions are used because it is apparently impossible to
   determine which window generated the signal, so a separate callback
   is defined for each of the 10 windows being handled by the
   docker system.
*/
function onClose0() {onClose(0);}
function onClose1() {onClose(1);}
function onClose2() {onClose(2);}
function onClose3() {onClose(3);}
function onClose4() {onClose(4);}
function onClose5() {onClose(5);}
function onClose6() {onClose(6);}
function onClose7() {onClose(7);}
function onClose8() {onClose(8);}
function onClose9() {onClose(9);}

function onClose(slotIndex)
{
    clientList[slotIndex] = {};
    clientValid[slotIndex] = false;
    callDBus("org.andtru.wkdocker",
             "/docker",
             "org.andtru.wkdocker.DockerDaemon",
             "onClientClosed",
             slotIndex);
}

/* Callbacks initiated when the caption (title in the title
   bar) changes. Used to update the tooltip and (if enabled)
   pop up the "balloon" dialog.

   Multiple functions are used because it is apparently impossible to
   determine which window generated the signal, so a separate callback
   is defined for each of the 10 windows being handled by the
   docker system.
*/
function onCaptionChanged0() {onCaptionChanged(0);}
function onCaptionChanged1() {onCaptionChanged(1);}
function onCaptionChanged2() {onCaptionChanged(2);}
function onCaptionChanged3() {onCaptionChanged(3);}
function onCaptionChanged4() {onCaptionChanged(4);}
function onCaptionChanged5() {onCaptionChanged(5);}
function onCaptionChanged6() {onCaptionChanged(6);}
function onCaptionChanged7() {onCaptionChanged(7);}
function onCaptionChanged8() {onCaptionChanged(8);}
function onCaptionChanged9() {onCaptionChanged(9);}

function onCaptionChanged(slotIndex)
{
    callDBus("org.andtru.wkdocker",
             "/docker",
             "org.andtru.wkdocker.DockerDaemon",
             "onCaptionChanged",
             slotIndex,
             (clientList[slotIndex] && clientList[slotIndex]["WindowID"] ? clientList[slotIndex]["WindowID"].caption : "")
            );
}

/* Called after the user selects Undock All from
   the system tray icon's context menu.
*/
function undockAll()
{
    for (var i = 0; i < NUM_SLOTS; ++i) {
        clientList[i] = {};
        clientValid[i] = false;
    }
}

/* Close a window by selecting the option from the
   context menu.
*/
function closeWindow(slotIndex)
{
    if (!clientValid[slotIndex]) {
        return;
    }
    clientList[slotIndex]["WindowID"].closeWindow();
}

// Request global pick shortcut from the daemon and register it. Fallback to Meta+Shift+P.
// Register default shortcuts immediately so synchronous environments (tests)
// see the shortcuts. These may be re-registered by the daemon-provided value.
// Default registrations for synchronous test environment
registerShortcut("dockerPickWindow", "dockerPickWindow", "Meta+Shift+P", pickWindow);
registerShortcut("dockerPickWindowAlt", "dockerPickWindowAlt", "Ctrl+Alt+P", pickWindow);
registerShortcut("dockerCommandAvailable", "dockerCommandAvailable", "", dockerCommandAvailable);

// No runtime DBus query here: the pick shortcut defaults are registered above.
// The tray applet provides a GUI action that persists a shortcut via DBus.

// Subscribe to windowAdded for auto-dock
try {
    workspace.windowAdded.connect(function(win) { maybeAutoDock(win); });
} catch (e) {}

// One-time scan of existing windows on bootstrap
try {
    rescanWindows();
} catch (e) {}
