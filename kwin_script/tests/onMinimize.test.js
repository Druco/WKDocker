import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain, fakeWindow } from './test_utils/load-main.js';

test('onMinimize tracks minimized state and toggles skip flags', () => {
  const { context } = loadMain();
  const win = fakeWindow();
  context.clientValid[0] = true;
  context.clientList[0] = {
    WindowID: win,
    SkipPager: true,
    SkipTaskBar: true,
    Minimized: false
  };
  win.minimized = true;
  context.onMinimize();
  assert.equal(context.clientList[0].Minimized, true);
  assert.equal(win.skipTaskbar, true);
  assert.equal(win.skipSwitcher, true);
  win.minimized = false;
  context.onMinimize();
  assert.equal(win.skipTaskbar, true);
  assert.equal(win.skipPager, true);
});
