// V35 real production service.h parser test on Windows. service35_cli.exe is
// compiled from the real service.h + api.h + V35 page/store code; only POSIX
// socket syscalls are shimmed in memory. Covers the page GET, V/F lines, city
// and pure config through HTTP, wrong PIN, and management expiry/close cleanup.
const fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),wd=path.join(__dirname,'http35-run'),exe=paths.exe('service35_cli'),PIN='582613',HOST='192.168.1.25:8828';
fs.rmSync(wd,{recursive:true,force:true});fs.mkdirSync(wd,{recursive:true});
let now=Date.parse('2027-03-01T10:00:00+08:00')/1000;
let state={rev:1,srev:1};
function parse(body){const a=body.split('\n');const S=a.find(x=>x.startsWith('S ')),W=a.find(x=>x.startsWith('W '));const V=a.find(x=>x.startsWith('V ')),F=a.find(x=>x.startsWith('F '));return {rev:+a[0],srev:+S.split(' ')[1],w:W.split(' ').slice(1).map(Number),v:V.split(' ').slice(1).map(Number),f:F.split(' ').slice(1).map(Number),notes:a.filter(x=>x.startsWith('N ')).length};}
function send(raw,{chunk=0,at=now}={}){
 const out=path.join(wd,'response.bin');fs.rmSync(out,{force:true});
 const r=cp.spawnSync(exe,[String(state.rev),String(state.srev),out],{cwd:wd,input:raw,env:{...process.env,KD32_NOW:String(at),...(chunk?{SERVICE_RECV_CHUNK:String(chunk)}:{})}});
 if(r.error)throw r.error;if(r.status!==0)throw new Error('cli exit '+r.status+' '+r.stderr);
 const logs=r.stdout.toString();const buf=fs.existsSync(out)?fs.readFileSync(out):Buffer.alloc(0);let status=0,body=Buffer.alloc(0);
 if(buf.length){const i=buf.indexOf('\r\n\r\n');assert(i>0,'bad HTTP response');const head=buf.subarray(0,i).toString();status=Number(/^HTTP\/1\.1 (\d+)/.exec(head)[1]);body=buf.subarray(i+4);const cl=/^Content-Length: (\d+)$/mi.exec(head);assert(cl,'no Content-Length');assert.equal(body.length,Number(cl[1]),'HTTP Content-Length mismatch');}
 return {status,body,text:body.toString('utf8'),logs};
}
function post(op,text='',img=Buffer.alloc(0),{rev=state.rev,nowAt=now,chunk=97,staticSrev=state.srev,lower=false}={}){
 const ver='SWAMDKX'.includes(op[0])?staticSrev:(op==='R'?'0':rev);
 const body=Buffer.concat([Buffer.from(PIN+'\n'+ver+'\n'+op+'\n'+text+'\n'),img]);
 const headers=lower?[`host: ${HOST}`,`x-desk: 28`,`content-length: ${body.length}`,`content-type: text/plain;charset=UTF-8`]:[`Host: ${HOST}`,'X-Desk: 28','Content-Type: text/plain;charset=UTF-8',`Origin: http://${HOST}`,`Referer: http://${HOST}/`,'Accept: */*','Accept-Language: zh-CN,zh-Hans;q=0.9','Content-Length: '+body.length,'Connection: keep-alive'];
 const raw=Buffer.concat([Buffer.from(['POST /tasks HTTP/1.1',...headers,'',''].join('\r\n')),body]);
 return send(raw,{chunk,at:nowAt});
}
function apply(res){assert.equal(res.status,200,res.text);const p=parse(res.text);state.rev=p.rev;state.srev=p.srev;return p;}
// 1) GET / is the real embedded V35 phone page, byte-for-byte.
const phone=fs.readFileSync(path.join(paths.web,'phone.html'));
let res=send(Buffer.from(['GET / HTTP/1.1',`Host: ${HOST}`,'Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8','Accept-Language: zh-CN,zh-Hans;q=0.9','Connection: keep-alive','',''].join('\r\n')));
assert.equal(res.status,200);assert.equal(res.body.length,phone.length);assert(res.body.equals(phone));
assert(res.logs.includes('mgmt diag page sent'));
for(const id of ['citySearch','cityApply','pureToggle','focusStats'])assert(res.text.includes(`id="${id}"`),'page missing '+id);
console.log('PASS real service.h GET /: HTTP200, V35 phone.html byte-identical ('+phone.length+' bytes), page sent');
// 2) R shows V default city/pure and F focus line; notes response untouched.
let r=post('R','',Buffer.alloc(0),{chunk:61});let p=apply(r);
assert.equal(p.notes,5);assert.deepEqual(p.v,[0,0]);assert.deepEqual(p.f,[0,0]);
assert(r.logs.includes('mgmt diag post op=R status=200'));
console.log('PASS real service.h POST R with chunked recv: 5 notes, V 0 0 (徐州/pure off), F 0 0');
// 3) City and pure toggles through the real parser with Safari-like headers, then persist.
r=post('K01','',Buffer.alloc(0),{chunk:53,lower:true});p=apply(r);
assert.deepEqual(p.v,[1,0]);assert(r.logs.includes('mgmt diag post op=K status=200'));assert(fs.existsSync(path.join(wd,'place35.dat')));
console.log('PASS real HTTP K01 (lowercase headers, 53-byte recv): V 1 0 saved');
r=post('X1','',Buffer.alloc(0),{chunk:53});p=apply(r);assert.deepEqual(p.v,[1,1]);assert(r.logs.includes('mgmt diag post op=X status=200'));
r=post('R','',Buffer.alloc(0),{chunk:53});p=apply(r);assert.deepEqual(p.v,[1,1]);
console.log('PASS real HTTP X1: V 1 1 persisted across a fresh service.h process');
// 4) Stale settings revision K is 409 (no change).
r=post('K02','',Buffer.alloc(0),{staticSrev:state.srev-1});assert.equal(r.status,409);assert(r.logs.includes('mgmt diag post op=K status=409'));
r=post('R','',Buffer.alloc(0));p=apply(r);assert.deepEqual(p.v,[1,1]);
console.log('PASS real HTTP stale K revision -> 409, city/pure unchanged');
// 5) Default page still served after writes; wrong PIN still 403.
res=send(Buffer.from(['GET / HTTP/1.1',`Host: ${HOST}`,'Connection: close','',''].join('\r\n')));
assert.equal(res.status,200);assert(res.body.equals(phone));
const wrong=Buffer.from('000000\n'+state.rev+'\nR\n\n');
const raw=Buffer.concat([Buffer.from(['POST /tasks HTTP/1.1',`Host: ${HOST}`,'X-Desk: 28',`Content-Length: ${wrong.length}`,'',''].join('\r\n')),wrong]);
res=send(raw);assert.equal(res.status,403);assert(res.logs.includes('mgmt diag post op=R status=403'));
console.log('PASS page still byte-identical after config writes; wrong PIN -> 403 diagnostic');
// 6) Real service.h lifecycle: expiry/user close/failure cleanup.
const lc=cp.spawnSync(exe,['lifecycle'],{cwd:wd,encoding:'utf8',env:{...process.env,KD32_NOW:String(now)}});
assert.equal(lc.status,0,lc.stderr);assert(lc.stdout.includes('lifecycle PASS'));assert(lc.stdout.includes('mgmt diag inbound-removed'));
console.log('PASS management lifecycle: expiry/close/failures stop listener, drop connections, clear pin, release temporary allow rule');
console.log('HTTP35 PASS');
