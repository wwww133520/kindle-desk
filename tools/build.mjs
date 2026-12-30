// Reproducible V36 build: validate tools, generate data/headers, compile ARM,
// package and hash. Set ZIG and PYTHON when they are not on PATH.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const python = process.env.PYTHON || (process.platform === 'win32' ? 'python' : 'python3');
const run = (cmd, args, extraEnv = {}) => {
  const r = spawnSync(cmd, args, { cwd: root, stdio: 'inherit', env: { ...process.env, ...extraEnv } });
  if (r.error) throw r.error;
  if (r.status !== 0) process.exit(r.status);
};
run(process.execPath, [path.join(root, 'tools', 'check-toolchain.mjs')]);
run(process.execPath, [path.join(root, 'tools', 'generate-lunar.mjs')]);
run(process.execPath, [path.join(root, 'tools', 'generate-cities.mjs')]);
run(python, [path.join(root, 'tools', 'generate-glyphs.py')]);
run(process.execPath, [path.join(root, 'tools', 'generate-phone.mjs')]);
run(process.execPath, [path.join(root, 'tools', 'build-arm.mjs')]);
run(python, [path.join(root, 'tools', 'package-arm.py')]);

const read = rel => crypto.createHash('sha256').update(fs.readFileSync(path.join(root, rel))).digest('hex').toUpperCase();
const info = {
  version: '36',
  region: process.env.KD36_REGION || 'cn',
  generated_utc: null,
  note: 'Timestamps are intentionally omitted so repeated builds have the same inputs and report shape.',
  hashes: {
    'documents/desk36/clock': read('documents/desk36/clock'),
    'build/Kindle-Desk-V36-ARM-candidate.zip': read('build/Kindle-Desk-V36-ARM-candidate.zip'),
    'src/generated/glyph.h': read('src/generated/glyph.h'),
    'src/generated/phone.h': read('src/generated/phone.h'),
    'config/regions/cn/cities.h': read('config/regions/cn/cities.h'),
  },
};
fs.writeFileSync(path.join(root, 'build', 'V36-build-info.json'), JSON.stringify(info, null, 2) + '\n', 'utf8');
console.log('V36 CANDIDATE BUILD PASS');
