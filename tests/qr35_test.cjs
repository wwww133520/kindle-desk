// V35 QR acceptance: decode the REAL matrix emitted by the device encoder
// (tests/qrtest.exe, built from qr.h) with jsQR. Checks payload, UTF-8 byte
// length limit, quiet zone of 4 modules and rejects pin injection by design.
const {PNG}=require('pngjs'),jsQR=require('jsqr'),cp=require('child_process'),path=require('path'),assert=require('assert'),fs=require('fs');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),exe=paths.exe('qrtest');
function matrix(text){
 const r=cp.spawnSync(exe,[text],{cwd:root});
 if(r.status!==0)throw new Error('qrtest exit '+r.status+' for '+text);
 const rows=r.stdout.toString().trim().split(/\r?\n/);
 assert.equal(rows.length,29);for(const row of rows)assert.equal(row.length,29);
 return rows.map(row=>[...row].map(c=>c==='#'));
}
function decode(rows){
 const scale=8,quiet=4,n=29+quiet*2,w=n*scale;
 const png=new PNG({width:w,height:w});
 for(let y=0;y<w;y++)for(let x=0;x<w;x++){
  const mx=Math.floor(x/scale)-quiet,my=Math.floor(y/scale)-quiet;
  const dark=mx>=0&&mx<29&&my>=0&&my<29&&rows[my][mx];
  const i=(y*w+x)*4,v=dark?0:255;png.data[i]=v;png.data[i+1]=v;png.data[i+2]=v;png.data[i+3]=255;
 }
 return jsQR(new Uint8ClampedArray(png.data),w,w);
}
const payloads=['http://192.168.1.25:8828','http://10.0.0.1:8828','http://192.168.100.200:8828','http://172.16.0.9:65535','http://192.168.1.25:8828/a'];
for(const p of payloads){
 const rows=matrix(p);const out=decode(rows);
 assert(out&&out.data===p,'decode failed for '+p);
 console.log('PASS decode '+JSON.stringify(p)+' -> '+out.data);
}
// 42-byte maximum is representable; 43 must be refused by the encoder.
const max42='http://192.168.100.200:8828/abcdefghijklmn';assert.equal(Buffer.byteLength(max42),42);
let rows=matrix(max42);assert(decode(rows).data===max42);
console.log('PASS 42-byte payload decode');
assert.equal(cp.spawnSync(exe,[max42+'x']).status,2);
console.log('PASS 43-byte payload rejected by encoder (no truncation)');
// Encoder is fixed version 3 / ECC M.
const qr=fs.readFileSync(path.join(paths.core,'qr.h'),'utf8');
assert(/KD_QR_SIZE 29/.test(qr)&&/mask 0/.test(qr));
// kd_qr_draw paints a white (KD_QR_SIZE+8) background and shifts modules by 4.
assert(/gc=gc_white;box\(ox,oy,\(KD_QR_SIZE\+8\)\*scale,\(KD_QR_SIZE\+8\)\*scale\)/.test(qr));
assert(/box\(ox\+\(x\+4\)\*scale,oy\+\(y\+4\)\*scale,scale,scale\)/.test(qr));
console.log('PASS 4-module white quiet zone drawn by device code');
// The UI must encode only `address` (never pin). Static check of tasks() call.
const items=fs.readFileSync(path.join(paths.core,'items.h'),'utf8');
assert(/kd_qr_draw\(address/.test(items),'tasks() must draw QR from address only');
assert(!/kd_qr_draw\([^)]*pin/.test(items),'QR must never include pin');
assert(/b\[i\]=\(unsigned char\)address\[i\]/.test(items),'manual address must stay visible');
assert(/text\(960,344,36,b\)/.test(items)&&/atoi\(pin\)/.test(items),'manual pin must stay visible');
console.log('PASS QR payload is LAN address only; manual address and pairing code remain');
// A fresh payload must not reuse the previous matrix (hash/version bits differ).
assert.notDeepEqual(matrix('http://192.168.1.25:8828'),matrix('http://10.0.0.1:8828'));
console.log('QR35 PASS');
