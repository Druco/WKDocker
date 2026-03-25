import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain, fakeWindow } from './test_utils/load-main.js';

test('getAvailableSetup stores defaults and applies Sticky after initialization', () => {
  const { context } = loadMain();
  const win = fakeWindow();
  context.clientList[0] = { WindowID: win, Initialized: false };
  context.clientValid[0] = true;
  context.getAvailableSetup(0);
  const call = context.callLog.pop();
  const cb = call[call.length - 1];
  cb(0, true, false, true, false, true);
  const entry = context.clientList[0];
  assert.equal(entry.Initialized, true);
  assert.equal(entry.SkipPager, true);
  assert.equal(entry.SkipTaskBar, false);
  assert.equal(win.minimized, true);
});

test('getAvailableSetup applies updates and updates window flags when not minimized', () => {
  const { context } = loadMain();
  const win = fakeWindow();
  context.clientList[1] = { WindowID: win, Initialized: true, Minimized: false };
  context.clientValid[1] = true;
  context.getAvailableSetup(1);
  const call = context.callLog.pop();
  const cb = call[call.length - 1];
  cb(1, false, true, false, true, false);
  const entry = context.clientList[1];
  assert.equal(entry.SkipPager, false);
  assert.equal(entry.SkipTaskBar, true);
  assert.equal(win.skipSwitcher, false);
  assert.equal(win.skipTaskbar, true);
});
