// Regenerate the embedded phone page from src/web/phone.html. The generated
// header is a pure byte array with an explicit trailing NUL.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const bytes = fs.readFileSync(path.join(root, 'src', 'web', 'phone.html'));
if (bytes.length + 512 >= 32768) throw new Error('Management page exceeds response buffer');
const out = path.join(root, 'src', 'generated', 'phone.h');
fs.mkdirSync(path.dirname(out), { recursive: true });
const tmp = out + '.tmp';
fs.writeFileSync(tmp, 'static const unsigned char html[]={' + Array.from(bytes).join(',') + ',0};', 'utf8');
fs.renameSync(tmp, out);
console.log(`phone.h: ${bytes.length} source bytes + NUL`);
