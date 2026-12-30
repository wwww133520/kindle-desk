// Verify the pinned build toolchain before generating a release candidate.
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const pins = JSON.parse(fs.readFileSync(path.join(root, 'tools', 'versions.json'), 'utf8'));
const python = process.env.PYTHON || (process.platform === 'win32' ? 'python' : 'python3');
const zig = process.env.ZIG || 'zig';
const checks = [
  ['node', process.versions.node, pins.node],
  ['zig', spawnSync(zig, ['version'], { encoding: 'utf8' }), pins.zig, true],
  ['python', spawnSync(python, ['--version'], { encoding: 'utf8' }), pins.python, true],
  ['Pillow', spawnSync(python, ['-c', 'import PIL;print(PIL.__version__)'], { encoding: 'utf8', env: { ...process.env, PYTHONIOENCODING: 'utf-8' } }), pins.pillow, true],
];
let bad = 0;
for (const [name, actual, expected, fromCommand] of checks) {
  let value = actual;
  if (fromCommand) {
    if (actual.error) value = `not found (${actual.error.message})`;
    else if (actual.status !== 0) value = `error: ${actual.stderr.trim()}`;
    else value = (name === 'python' ? actual.stdout : actual.stdout).trim().replace(/^Python\s+/, '');
  }
  const ok = value === expected;
  console.log(`${ok ? 'OK  ' : 'FAIL'} ${name}: ${value} (pinned ${expected})`);
  if (!ok) bad++;
}
if (bad) process.exit(1);
console.log('Toolchain versions match tools/versions.json');
