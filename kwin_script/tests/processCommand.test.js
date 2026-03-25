import test from 'node:test';
import assert from 'node:assert/strict';
import { loadMain } from './test_utils/load-main.js';

test('processCommand dispatches into handlers and updates currentClientIndex', () => {
  const { context, consts } = loadMain();
  const invoked = [];
  context.toggleWindowState = (slot) => invoked.push(['toggle', slot]);
  context.undockWindow = (slot) => invoked.push(['undock', slot]);
  context.undockAll = () => invoked.push(['undockAll']);
  context.closeWindow = (slot) => invoked.push(['close', slot]);
  context.getAvailableSetup = (slot) => invoked.push(['setup', slot]);

  context.processCommand(2, consts.TOGGLE_WINDOW_STATE);
  context.processCommand(3, consts.UNDOCK_WINDOW);
  context.processCommand(4, consts.UNDOCK_ALL);
  context.processCommand(5, consts.CLOSE_WINDOW);
  context.processCommand(6, consts.SETUP_AVAILABLE);

  assert.deepEqual(invoked, [
    ['toggle', 2],
    ['undock', 3],
    ['undockAll'],
    ['close', 5],
    ['setup', 6]
  ]);
  assert.equal(context.currentClientIndex, 6);
});
