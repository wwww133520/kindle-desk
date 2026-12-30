// Build the static ARM (arm-linux-musleabihf) Kindle Desk V36 clock.
// Use --zig <path> or ZIG to select a pinned Zig 0.13.0 compiler.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const region = process.env.KD36_REGION || 'cn';
const argi = process.argv.indexOf('--zig');
const zig = argi > 0 ? process.argv[argi + 1] : (process.env.ZIG || 'zig');
const out = path.join(root, 'build', 'clock');
fs.mkdirSync(path.dirname(out), { recursive: true });
const version = spawnSync(zig, ['version'], { encoding: 'utf8' });
if (version.error) throw version.error;
if (version.status !== 0) throw new Error(`cannot run Zig: ${version.stderr}`);
if (version.stdout.trim() !== '0.13.0') throw new Error(`Zig 0.13.0 required, got ${version.stdout.trim()}`);
const args = [
  'cc', '-target', 'arm-linux-musleabihf', '-Os', '-static', '-s', '-Wl,--build-id=none',
  '-I', path.join(root, 'src', 'core'),
  '-I', path.join(root, 'src', 'platform', 'pw4'),
  '-I', path.join(root, 'src', 'generated'),
  '-I', path.join(root, 'config', 'regions', region),
  '-o', out, path.join(root, 'src', 'platform', 'pw4', 'clock.c'), '-lm',
];
const r = spawnSync(zig, args, { cwd: root, stdio: 'inherit' });
if (r.error) throw r.error;
if (r.status !== 0) process.exit(r.status);
const bin = fs.readFileSync(out);
if (bin.readUInt8(0) !== 0x7f || bin.toString('ascii', 1, 4) !== 'ELF' || bin[4] !== 1) {
  throw new Error('not an ELF32 output');
}
if (bin[5] !== 1) throw new Error('not a little-endian ARM output');
if (bin.readUInt16LE(18) !== 40) throw new Error('ELF machine is not ARM (40)');
const phoff = bin.readUInt32LE(28), phentsize = bin.readUInt16LE(42), phnum = bin.readUInt16LE(44);
for (let i = 0; i < phnum; i++) {
  const type = bin.readUInt32LE(phoff + i * phentsize);
  if (type === 2 || type === 3) throw new Error('ARM binary has PT_DYNAMIC/PT_INTERP (not static)');
}
if (bin.includes(Buffer.from('KD32_NOW'))) throw new Error('ARM binary contains test-only clock hook');
const sha = crypto.createHash('sha256').update(bin).digest('hex').toUpperCase();
const deploy = path.join(root, 'documents', 'desk36', 'clock');
fs.mkdirSync(path.dirname(deploy), { recursive: true });
fs.copyFileSync(out, deploy);
fs.writeFileSync(path.join(root, 'build', 'clock.sha256'), `${sha}  documents/desk36/clock\n`);
console.log(`ARM build ok: ${bin.length} bytes SHA-256 ${sha}`);
