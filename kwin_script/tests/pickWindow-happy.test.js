import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain, fakeWindow } from './test_utils/load-main.js';

test('pickWindow selects first free slot and enqueues addNewWindow', () => {
  const { context, callLog, consts } = loadMain();
  const win = fakeWindow({ caption: 'Happy' });
  // ensure no existing dock for this appKey
  context.clientList[0] = {};
  context.clientValid[0] = false;
  context.workspace.activeWindow = win;
  context.pickWindow();
  assert.equal(callLog.length, 1);
  const args = callLog[0];
  assert.equal(args[4], 0);
  assert.equal(args[3], 'addNewWindow');
  assert.equal(context.clientValid[0], true);
  assert.equal(context.clientList[0].WindowID, win);
  assert.equal(context.clientList[0].Initialized, false);
});
