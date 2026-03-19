import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain, fakeWindow } from './test_utils/load-main.js';

test('pickWindow rejects already docked window', () => {
  const { context, callLog, consts } = loadMain();
  const win = fakeWindow({ resourceClass: 'AppA' });
  context.clientValid[0] = true;
  context.clientList[0] = { WindowID: win };
  context.workspace.activeWindow = win;
  context.pickWindow();
  assert.equal(callLog.length, 1);
  const args = callLog[0];
  assert.equal(args[3], 'addNewWindow');
  assert.equal(args[4], consts.ALREADY_DOCKED);
});

test('pickWindow rejects non-normal windows', () => {
  const { context, callLog, consts } = loadMain();
  const win = fakeWindow({ normalWindow: false });
  context.workspace.activeWindow = win;
  context.pickWindow();
  assert.equal(callLog[0][4], consts.NOT_NORMAL_WINDOW);
});

test('pickWindow signals slots full', () => {
  const { context, callLog, consts } = loadMain();
  const win = fakeWindow({ caption: 'Full' });
  for (let i = 0; i < consts.NUM_SLOTS; ++i) {
    context.clientValid[i] = true;
    context.clientList[i].WindowID = fakeWindow({ resourceClass: `App${i}` });
  }
  context.workspace.activeWindow = win;
  context.pickWindow();
  const args = callLog[0];
  assert.equal(args[4], consts.SLOTS_FULL);
  assert.equal(args[5], win.resourceClass);
});
