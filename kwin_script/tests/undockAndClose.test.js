import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain, fakeWindow } from './test_utils/load-main.js';

test('undockWindow restores window visibility state and clears slot bookkeeping', () => {
  const { context } = loadMain();
  const win = fakeWindow({ minimized: true });
  context.clientValid[2] = true;
  context.clientList[2] = {
    WindowID: win,
    Minimized: true
  };
  context.undockWindow(2);
  assert.equal(context.clientValid[2], false);
  assert.equal(Object.keys(context.clientList[2]).length, 0);
  assert.equal(win.minimized, false);
});

test('undockAll clears every slot', () => {
  const { context, consts } = loadMain();
  for (let i = 0; i < consts.NUM_SLOTS; ++i) {
    context.clientValid[i] = true;
    context.clientList[i] = { WindowID: fakeWindow(), Minimized: true };
  }
  context.undockAll();
  for (let i = 0; i < consts.NUM_SLOTS; ++i) {
    assert.equal(context.clientValid[i], false);
    assert.equal(Object.keys(context.clientList[i]).length, 0);
  }
});

test('closeWindow requests the window to close', () => {
  const { context } = loadMain();
  const win = fakeWindow();
  let closed = false;
  win.closeWindow = () => { closed = true; };
  context.clientValid[3] = true;
  context.clientList[3] = { WindowID: win };
  context.closeWindow(3);
  assert.equal(closed, true);
});
