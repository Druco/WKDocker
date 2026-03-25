import assert from 'assert';
import { readFileSync } from 'fs';
import vm from 'vm';

const code = readFileSync(new URL('../WKDocker/contents/code/main.js', import.meta.url));

const sandbox = {
  workspace: { currentDesktop: 1, stackingOrder: [] },
  callDBus: function() {},
  registerShortcut: function(name, desc, key, cb) {
    sandbox.registered = sandbox.registered || [];
    sandbox.registered.push(name);
  }
};

vm.createContext(sandbox);
vm.runInContext(code.toString(), sandbox);

assert(sandbox.registered.includes('dockerPickWindow'));
assert(sandbox.registered.includes('dockerCommandAvailable'));

console.log('bootstrap OK');
