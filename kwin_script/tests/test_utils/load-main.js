import fs from 'fs';
import vm from 'vm';

const mainSource = fs.readFileSync(new URL('../../WKDocker/contents/code/main.js', import.meta.url), 'utf8');
const constNumbers = {};
const regex = /const\s+(\w+)\s*=\s*(-?\d+);/g;
let match;
while ((match = regex.exec(mainSource)) !== null) {
  constNumbers[match[1]] = Number(match[2]);
}

export function loadMain(overrides = {}) {
  const callLog = [];
  const shortcuts = {};
  const workspace = {
    currentDesktop: 1,
    stackingOrder: [],
    activeWindow: null
  };

  const sandbox = {
    workspace,
    callDBus(...args) {
      callLog.push(args);
      if (overrides.callDBus) {
        overrides.callDBus(...args);
      }
    },
    registerShortcut(name, description, key, cb) {
      shortcuts[name] = cb;
    },
    console,
    callLog,
    shortcuts
  };

  vm.createContext(sandbox);
  vm.runInContext(mainSource, sandbox);

  const numSlots = constNumbers.NUM_SLOTS || 10;
  sandbox.clientList = sandbox.clientList || [];
  sandbox.clientValid = sandbox.clientValid || [];
  for (let i = 0; i < numSlots; ++i) {
    sandbox.clientList[i] = sandbox.clientList[i] || {};
    sandbox.clientValid[i] = sandbox.clientValid[i] || false;
  }

  return { context: sandbox, callLog, workspace, shortcuts, consts: constNumbers };
}

export function fakeWindow(overrides = {}) {
  const win = {
    resourceClass: overrides.resourceClass || 'TestApp',
    caption: overrides.caption || 'TestApp',
    normalWindow: overrides.normalWindow !== undefined ? overrides.normalWindow : true,
    moveable: overrides.moveable !== undefined ? overrides.moveable : true,
    desktops: overrides.desktops || [1],
    onAllDesktops: overrides.onAllDesktops || false,
    minimized: overrides.minimized || false,
    skipTaskbar: overrides.skipTaskbar || false,
    skipSwitcher: overrides.skipSwitcher || false,
    minimizedChanged: { connect: () => {} },
    closed: { connect: () => {} },
    captionChanged: { connect: () => {} },
    closeWindow() {
      win.closedByTest = true;
    }
  };
  return win;
}
