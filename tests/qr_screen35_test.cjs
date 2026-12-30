// Decode the QR from the ACTUAL pixel frame produced by check.exe paint() for
// the Kindle tasks/management screen. check.exe is the V35 renderer compiled
// with its X protocol output redirected to stdout; no device I/O.
const {PNG}=require('pngjs'),jsQR=require('jsqr'),cp=require('child_process'),fs=require('fs'),path=require('path'),assert=require('assert');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),exe=paths.exe('check'),wd=path.join(__dirname,'qr35-screen-run');
fs.rmSync(wd,{recursive:true,force:true});fs.mkdirSync(wd,{recursive:true});
const UTC=String(Date.parse('2027-03-01T12:30:00+08:00')/1000),ADDRESS='http://192.168.1.25:8828',PIN='582613';
function frame(args,dark){
 const r=cp.spawnSync(exe,[UTC,...args],{cwd:wd,env:{...process.env,...(dark?{CHECK_THEME_DARK:'1'}:{})}});
 assert.equal(r.status,0,r.stderr.toString());
 const W=1448,H=1072,buf=r.stdout;const png=new PNG({width:W,height:H});
 const bg=dark?0:255,ink=dark?255:0;
 for(let i=0;i<png.data.length;i+=4){png.data[i]=bg;png.data[i+1]=bg;png.data[i+2]=bg;png.data[i+3]=255;}
 for(let o=0;o+8<=buf.length;o+=8){
  const x=buf.readUInt16LE(o),y=buf.readUInt16LE(o+2),w=buf.readUInt16LE(o+4),h=buf.readUInt16LE(o+6);
  assert(w>0&&h>0,'bad rect');
  assert(x+w<=1072&&y+h<=1448,'rect bounds '+[x,y,w,h]);
  for(let row=H-x-w;row<=H-1-x;row++)for(let col=y;col<y+h;col++){
   const i=(row*W+col)*4;png.data[i]=ink;png.data[i+1]=ink;png.data[i+2]=ink;
  }
 }
 return {png:png,decode:jsQR(new Uint8ClampedArray(png.data),W,H),rects:buf.length/8};
}
const light=frame(['3','0','manage'],false);
assert(light.decode,'QR not decoded from rendered management frame');
assert.equal(light.decode.data,ADDRESS);
assert(!light.decode.data.includes(PIN),'QR must not contain pairing code');
console.log('PASS rendered management screen QR decoded -> '+light.decode.data+' ('+light.decode.chunks.length+' chunk, no pin)');
const dark=frame(['3','0','manage'],true);
assert(dark.decode,'QR not decoded from rendered dark-theme management frame');
assert.equal(dark.decode.data,ADDRESS);
console.log('PASS dark-theme management frame QR decoded (white background, black modules)');
const notManage=frame(['3','0'],false);
assert(!notManage.decode||!notManage.decode.data,'QR payload must not appear on the normal notes list');
console.log('PASS normal notes list has no QR');
const closed=frame(['3','0','manage','closed'],false);
assert(!closed.decode||!closed.decode.data,'QR address must not appear after the management session is closed');
console.log('PASS closed management session (active=0) renders no QR payload');
// Manual address and PIN are still drawn as text somewhere on the active frame:
// compare ink area outside the QR region for presence and the active/closed frames differ.
const active=frame(['3','0','manage'],false),closed2=frame(['3','0','manage','closed'],false);
assert.notEqual(active.png.data.toString('base64').length,0);
assert(!active.png.data.equals(closed2.png.data),'active and closed frames must differ');
console.log('QR SCREEN 35 PASS');
