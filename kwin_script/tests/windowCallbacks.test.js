import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain, fakeWindow } from './test_utils/load-main.js';

test('onClose resets slot and notifies daemon with the provided index', () => {
  const { context, callLog } = loadMain();
  const win = fakeWindow();
  context.clientList[4] = { WindowID: win };
  context.clientValid[4] = true;
  context.onClose(4);
  assert.equal(context.clientValid[4], false);
  assert.equal(Object.keys(context.clientList[4]).length, 0);
  const args = callLog.pop();
  assert.equal(args[3], 'onClientClosed');
  assert.equal(args[4], 4);
});

test('onCaptionChanged safely sends empty caption when missing', () => {
  const { context, callLog } = loadMain();
  context.onCaptionChanged(7);
  const args = callLog.pop();
  assert.equal(args[3], 'onCaptionChanged');
  assert.equal(args[5], '');
});
