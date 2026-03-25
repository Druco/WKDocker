import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain, fakeWindow } from './test_utils/load-main.js';

test('toggleWindowState iconifies the active focused window', () => {
  const { context } = loadMain();
  const win = fakeWindow({ caption: 'Top', desktops: [1] });
  // Ensure window is the active/focused window even if stackingOrder may differ
  context.workspace.activeWindow = win;
  context.clientValid[0] = true;
  context.clientList[0] = {
    WindowID: win,
    SkipTaskBar: false,
    SkipPager: false,
    Minimized: false,
    LockToDesktop: false
  };
  context.toggleWindowState(0);
  assert.equal(win.minimized, true);
  assert.equal(context.clientList[0].Minimized, true);
  assert.equal(win.skipTaskbar, true);
  assert.equal(win.skipSwitcher, true);
});

test('toggleWindowState minimizes focused window even if stackingOrder has another on top', () => {
  const { context } = loadMain();
  const win = fakeWindow({ caption: 'Focused' });
  const top = fakeWindow({ caption: 'Other' });
  // stackingOrder indicates 'top' is visually above, but activeWindow is 'win'
  context.workspace.stackingOrder = [win, top];
  context.workspace.activeWindow = win;
  context.clientValid[0] = true;
  context.clientList[0] = {
    WindowID: win,
    SkipTaskBar: false,
    SkipPager: false,
    Minimized: false,
    LockToDesktop: false
  };
  context.toggleWindowState(0);
  assert.equal(win.minimized, true);
  assert.equal(context.clientList[0].Minimized, true);
  assert.equal(win.skipTaskbar, true);
  assert.equal(win.skipSwitcher, true);
});

test('toggleWindowState restores then minimizes on consecutive clicks', () => {
  const { context } = loadMain();
  const win = fakeWindow({ caption: 'Cycle', desktops: [1], minimized: true });
  context.clientValid[0] = true;
  context.clientList[0] = {
    WindowID: win,
    SkipTaskBar: false,
    SkipPager: false,
    Minimized: true,
    LockToDesktop: false
  };
  // First click: should restore
  context.toggleWindowState(0);
  assert.equal(win.minimized, false);
  assert.equal(context.clientList[0].Minimized, false);
  // Simulate it becoming the active window
  context.workspace.activeWindow = win;
  // Second click: should minimize
  context.toggleWindowState(0);
  assert.equal(win.minimized, true);
  assert.equal(context.clientList[0].Minimized, true);
});

test('toggleWindowState activates a visible window that was not on top', () => {
  const { context } = loadMain();
  const win = fakeWindow({ caption: 'Visible' });
  const top = fakeWindow({ caption: 'Other' });
  context.workspace.stackingOrder = [win, top];
  context.clientValid[0] = true;
  context.clientList[0] = {
    WindowID: win,
    SkipTaskBar: true,
    SkipPager: true,
    Minimized: false,
    LockToDesktop: false
  };
  context.toggleWindowState(0);
  assert.equal(context.workspace.activeWindow, win);
  assert.equal(win.skipTaskbar, true);
  assert.equal(win.skipSwitcher, true);
});

test('toggleWindowState moves a window to its desktop when LockToDesktop is true', () => {
  const { context } = loadMain();
  const win = fakeWindow({ caption: 'Remote', desktops: [2], onAllDesktops: false });
  context.workspace.currentDesktop = 1;
  context.clientValid[0] = true;
  context.clientList[0] = {
    WindowID: win,
    SkipTaskBar: false,
    SkipPager: false,
    Minimized: true,
    LockToDesktop: true
  };
  context.toggleWindowState(0);
  assert.equal(context.workspace.currentDesktop, 2);
  assert.equal(win.minimized, false);
});
