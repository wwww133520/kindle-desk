// V35 API/config acceptance through the real bridge (real api.h + persistence).
// Covers K city selection, X pure-clock toggle, V/F response lines, settings
// revision conflicts, malformed requests, 507 without state change, and
// persistence across bridge restarts. No device I/O.
const fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),bridge=paths.exe('bridge'),seed=paths.exe('focus35_seed'),PIN='582613';
const base=path.join(__dirname,'api35-run');fs.rmSync(base,{recursive:true,force:true});fs.mkdirSync(base,{recursive:true});
const wd=path.join(base,'main');fs.mkdirSync(wd,{recursive:true});
const NOW=String(Date.parse('2027-03-01T10:00:00+08:00')/1000);
let rev=1,srev=1;
function raw(input,r=rev,s=srev,dir=wd,now=NOW){
 const p=cp.spawnSync(bridge,[String(r),String(s)],{cwd:dir,input,env:{...process.env,KD32_NOW:now}});
 assert.equal(p.status,0,p.stderr.toString());
 const out=p.stdout.toString(),i=out.indexOf('\n');
 return {status:Number(out.slice(0,i)),body:out.slice(i+1)};
}
function apply(res){if(res.status===200){const a=res.body.split('\n');rev=Number(a[0]);const S=a.find(x=>x.startsWith('S '));assert(S);srev=Number(S.split(' ')[1]);}return res}
function call(input,dir=wd,now=NOW){return apply(raw(input,rev,srev,dir,now))}
const V=b=>{const m=/^V (\d+) (\d+)$/m.exec(b);return m?[+m[1],+m[2]]:null};
const F=b=>{const m=/^F (\d+) (\d+)$/m.exec(b);return m?[+m[1],+m[2]]:null};
// Defaults through a read-only R.
let r=call(`${PIN}\n1\nR\n\n`);
assert.equal(r.status,200);assert.deepEqual(V(r.body),[0,0]);assert.deepEqual(F(r.body),[0,0]);
assert(/^S 1 \d \d \d$/m.test(r.body)&&/^W \d+ \d+ \d+ \d+$/m.test(r.body));
console.log('PASS fresh read: V 0 0 (徐州 default), F 0 0, S/W lines intact');
// Stale settings revision cannot switch city.
r=raw(`${PIN}\n0\nK01\n\n`,rev,srev);assert.equal(r.status,409);assert.deepEqual(V(call(`${PIN}\n${srev}\nR\n\n`).body),[0,0]);
console.log('PASS stale settings revision -> 409, city unchanged');
// Valid city save (2-digit phone form K02).
r=call(`${PIN}\n${srev}\nK02\n\n`);assert.equal(r.status,200);assert.deepEqual(V(r.body),[2,0]);
r=raw(`${PIN}\n${srev}\nR\n\n`,rev,srev);assert.equal(r.status,200);assert.deepEqual(V(r.body),[2,0]);
assert(fs.existsSync(path.join(wd,'place35.dat')));
console.log('PASS K02 -> 200, V 2 0, persisted and restored by a new bridge process (city 南京)');
// Pure-clock toggle X1/X0; wrong/duplicate forms rejected.
r=call(`${PIN}\n${srev}\nX1\n\n`);assert.equal(r.status,200);assert.deepEqual(V(r.body),[2,1]);
r=raw(`${PIN}\n${srev}\nR\n\n`,rev,srev);assert.deepEqual(V(r.body),[2,1]);
r=call(`${PIN}\n${srev}\nX0\n\n`);assert.equal(r.status,200);assert.deepEqual(V(r.body),[2,0]);
r=raw(`${PIN}\n${srev}\nR\n\n`,rev,srev);assert.deepEqual(V(r.body),[2,0]);
console.log('PASS X1/X0 -> 200, V pure flag updates and persists across restarts');
// Malformed requests never change config or settings revision.
for(const bad of ['K0a','K0001','K100','K\n','X2','X\n','X01']){
 const before=srev;
 r=raw(`${PIN}\n${srev}\n${bad}\n\n`,rev,srev);
 assert.equal(r.status,400,`expected 400 for ${JSON.stringify(bad)} got ${r.status}`);
 assert.equal(srev,before);
 const back=raw(`${PIN}\n${srev}\nR\n\n`,rev,srev);assert.deepEqual(V(back.body),[2,0]);
}
console.log('PASS malformed K/X (non-digit, too long, invalid id, X2, missing arg) -> 400, no state change');
// Missing newline after op.
r=raw(`${PIN}\n${srev}\nK01`,rev,srev);assert.equal(r.status,400);
// Out-of-range id is well-formed but rejected without state change.
r=raw(`${PIN}\n${srev}\nK59\n\n`,rev,srev);assert.equal(r.status,400);
// Valid one-digit form and leading-zero form both work.
r=call(`${PIN}\n${srev}\nK5\n\n`);assert.equal(r.status,200);assert.deepEqual(V(r.body),[5,0]);
r=call(`${PIN}\n${srev}\nK00\n\n`);assert.equal(r.status,200);assert.deepEqual(V(r.body),[0,0]);
console.log('PASS out-of-range/incomplete rejected; K5 and K00 accepted, default 徐州 restored');
// A failed atomic save returns 507 and keeps the old config/revision.
const badDir=path.join(base,'writefail');fs.mkdirSync(badDir);fs.mkdirSync(path.join(badDir,'place35.tmp'));
let br=raw(`${PIN}\n1\nR\n\n`,1,1,badDir);assert.equal(br.status,200);
let br2=raw(`${PIN}\n1\nK01\n\n`,1,1,badDir);assert.equal(br2.status,507);
let br3=raw(`${PIN}\n1\nR\n\n`,1,1,badDir);assert.equal(br3.status,200);assert.deepEqual(V(br3.body),[0,0]);assert.equal(br3.body.split('\n').find(x=>x.startsWith('S ')).split(' ')[1],'1');
console.log('PASS place35.tmp write failure -> 507, city/revision unchanged');
// F line reflects focus35.dat statistics today.
const fdir=path.join(base,'focus');fs.mkdirSync(fdir);
let p=cp.spawnSync(seed,[NOW],{cwd:fdir});assert.equal(p.status,0,p.stderr.toString());
let fr=raw(`${PIN}\n1\nR\n\n`,1,1,fdir,NOW);assert.equal(fr.status,200);assert.deepEqual(F(fr.body),[25,1]);
console.log('PASS API F 25 1 mirrors today focus minutes/completions from focus35.dat');
// Corrupt place35.dat is treated as defaults, not garbage state.
const cdir=path.join(base,'corrupt');fs.mkdirSync(cdir);fs.writeFileSync(path.join(cdir,'place35.dat'),'garbage');
let cr=raw(`${PIN}\n1\nR\n\n`,1,1,cdir);assert.equal(cr.status,200);assert.deepEqual(V(cr.body),[0,0]);
console.log('PASS corrupt place35.dat -> safe defaults 徐州 / pure off');
console.log('API35 PASS');
