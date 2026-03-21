import assert from 'assert';
import fs from 'fs';

const js = fs.readFileSync(new URL('../WKDocker/contents/code/main.js', import.meta.url), 'utf8');
const cpp = fs.readFileSync(new URL('../../applet/constants.h', import.meta.url), 'utf8');
const daemonHeader = fs.readFileSync(new URL('../../applet/dockerdaemon.h', import.meta.url), 'utf8');
const serviceFile = fs.readFileSync(new URL('../../applet/dbus-service/org.andtru.wkdocker.service.in', import.meta.url), 'utf8');

function find(pattern, src) {
  const m = src.match(pattern);
  return m ? m[1] : null;
}

const jsSlots = find(/const NUM_SLOTS\s*=\s*(\d+)/, js);
const cppSlots = find(/#define NUM_SLOTS\s+(\d+)/, cpp);
assert(jsSlots === cppSlots, 'NUM_SLOTS mismatch');

const serviceName = find(/Name=(.+)/, serviceFile);
assert(serviceName === 'org.andtru.wkdocker');
assert(js.includes('org.andtru.wkdocker.DockerDaemon'));
assert(js.includes('/docker'));

const daemonEnum = daemonHeader.match(/enum\s+Command\s*\{([\s\S]*?)\}/);
const jsCommandValues = {};
const cmdRegex = /const\s+(TOGGLE_WINDOW_STATE|UNDOCK_WINDOW|UNDOCK_ALL|CLOSE_WINDOW|SETUP_AVAILABLE|RESCAN_WINDOWS)\s*=\s*(\d+)/g;
let match;
while ((match = cmdRegex.exec(js)) !== null) {
  jsCommandValues[match[1]] = Number(match[2]);
}

if (daemonEnum) {
  const lines = daemonEnum[1].split(/,\s*/).map(line => line.replace(/\s+/g, ' ').trim()).filter(Boolean);
  let nextValue = 0;
  for (const line of lines) {
    const parts = line.replace(/,$/, '').split('=');
    const name = parts[0].trim();
    if (!name) continue;
    let value;
    if (parts.length > 1) {
      value = Number(parts[1].trim());
      nextValue = value + 1;
    } else {
      value = nextValue;
      nextValue = value + 1;
    }
    const jsName = name.replace(/([a-z])([A-Z])/g, '$1_$2').toUpperCase();
    assert.equal(jsCommandValues[jsName], value, `${name} contract mismatch`);
  }
}

const jsToggle = find(/const TOGGLE_WINDOW_STATE\s*=\s*(\d+)/, js);
assert(jsToggle === '4001');

console.log('contracts OK');
