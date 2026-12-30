// V36 first-run inheritance from V35.1: ../desk35 is read-only, only synthetic
// data files are copied once, existing desk36 files win, and no executable,
// log, marker or unrelated file is copied. All fixtures are synthetic.
const fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert'),crypto=require('crypto');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),base=path.join(__dirname,'migrate36-run'),PIN='582613';
const nowSec=Date.parse('2027-03-01T10:00:00+08:00')/1000;
fs.rmSync(base,{recursive:true,force:true});fs.mkdirSync(base,{recursive:true});
const scratch=path.join(base,'scratch');fs.mkdirSync(scratch);
function sha(p){return crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex')}
function tree(dir){const o={};for(const f of fs.readdirSync(dir).sort()){const p=path.join(dir,f);const s=fs.statSync(p);if(s.isFile())o[f]=sha(p);else if(s.isDirectory())o[f]='<dir>'}return o}
function bridge(dir,input,rev=1,srev=1){
 const r=cp.spawnSync(paths.exe('bridge'),[String(rev),String(srev)],{cwd:dir,input,env:{...process.env,KD32_NOW:String(nowSec)}});
 assert.equal(r.status,0,r.stderr.toString());
 const out=r.stdout.toString(),i=out.indexOf('\n');return {status:Number(out.slice(0,i)),body:out.slice(i+1)};
}
function order(body){return body.split('\n').filter(x=>x.startsWith('N ')).map(x=>{const m=/^N (\d+) [01] [01] (-?\d+) \d+ [01] (.*)$/.exec(x);assert(m,x);return m[1]+':'+m[3]});}
let r=cp.spawnSync(paths.exe('check'),['fixture'],{cwd:scratch});assert.equal(r.status,0,r.stderr.toString());
let rev=1;
function noteOp(op,title='',img=Buffer.alloc(0)){
 const body=Buffer.concat([Buffer.from(`${PIN}\n${rev}\n${op}\n${title}\n`),img]);
 const res=bridge(scratch,body,rev,1);assert.equal(res.status,200,'scratch op '+op+' -> '+res.status+' '+res.body.slice(0,120));
 rev=Number(res.body.split('\n')[0]);return res.body;
}
noteOp('C','浙江',Buffer.alloc(6720,0x11));noteOp('C','上海',Buffer.alloc(6720,0x33));
noteOp('P11');noteOp('O20');
let rs=bridge(scratch,Buffer.from(`${PIN}\n1\nR\n\n`),1,1);assert.equal(rs.status,200);
const scratchOrder=order(rs.body);assert(scratchOrder.length>=3);
let srev=Number(rs.body.split('\n').find(x=>x.startsWith('S ')).split(' ')[1]);
for(const op of ['K01','X1']){
 const res=bridge(scratch,Buffer.from(`${PIN}\n${srev}\n${op}\n\n`),rev,srev);assert.equal(res.status,200,op+' '+res.body.slice(0,100));
 rev=Number(res.body.split('\n')[0]);srev=Number(res.body.split('\n').find(x=>x.startsWith('S ')).split(' ')[1]);
}
let seeded=cp.spawnSync(paths.exe('focus35_seed'),[String(nowSec)],{cwd:scratch});assert.equal(seeded.status,0,seeded.stderr.toString());
rs=bridge(scratch,Buffer.from(`${PIN}\n1\nR\n\n`),rev,srev);assert.equal(rs.status,200);
assert(/^V 1 1$/m.test(rs.body),'scratch city/pure setup');assert(/^F 25 1$/m.test(rs.body),'scratch focus seed');
assert(fs.existsSync(path.join(scratch,'place35.dat'))&&fs.existsSync(path.join(scratch,'focus35.dat')));
fs.writeFileSync(path.join(scratch,'daily.dat'),'20810 4 8 60 7 0 1 2\n');
fs.writeFileSync(path.join(scratch,'prefs'),'1 0 1 0\n');
fs.writeFileSync(path.join(scratch,'xuzhou.json'),'{"fixture":"synthetic-xuzhou-weather"}');
for(let i=0;i<5;i++)fs.writeFileSync(path.join(scratch,`note${i}.bin`),Buffer.concat([Buffer.from(`legacy-${i}`.padEnd(101,'\0')),Buffer.alloc(6720,i+1)]));
fs.writeFileSync(path.join(scratch,'weather_1.json'),'{"fixture":"synthetic-suzhou-weather"}');

const sourceData=['daily.dat','prefs','notes32.dat','desk31.dat','xuzhou.json','note0.bin','note1.bin','note2.bin','note3.bin','note4.bin','place35.dat','focus35.dat','weather_1.json'];
for(const scenario of ['clean','existing']){
 const docs=path.join(base,scenario,'documents');const v35=path.join(docs,'desk35'),v36=path.join(docs,'desk36');
 fs.mkdirSync(v35,{recursive:true});fs.mkdirSync(v36,{recursive:true});
 for(const f of sourceData)fs.copyFileSync(path.join(scratch,f),path.join(v35,f));
 // Decoys prove the allow-list: none of these may enter desk36.
 fs.writeFileSync(path.join(v35,'clock'),'not-an-executable');
 fs.writeFileSync(path.join(v35,'power.sh'),'#!/bin/sh\nexit 1\n');
 fs.writeFileSync(path.join(v35,'kindle_desk35.sh'),'#!/bin/sh\nexit 1\n');
 fs.writeFileSync(path.join(v35,'.v35-initialized'),'old marker');
 fs.writeFileSync(path.join(v35,'desk35.log'),'synthetic log must not move');
 fs.writeFileSync(path.join(v35,'weather_99.json'),'{"outside":"catalogue"}');
 fs.writeFileSync(path.join(v35,'weather_1.tmp'),'temporary');
 fs.writeFileSync(path.join(v35,'private-note.txt'),'not an allowed data file');
 const before=tree(v35);
 if(scenario==='existing')fs.writeFileSync(path.join(v36,'prefs'),'2 0 2 1\n');
 r=bridge(v36,Buffer.from(`${PIN}\n1\nR\n\n`),1,1);assert.equal(r.status,200,r.body.slice(0,300));
 assert.deepEqual(tree(v35),before,'V35.1 source must stay byte-identical across first V36 run');
 for(const f of sourceData){
  if(f==='prefs'&&scenario==='existing')continue;
  assert(fs.existsSync(path.join(v36,f)),'not inherited '+f);assert.equal(sha(path.join(v36,f)),sha(path.join(v35,f)),f+' differs');
 }
 // weather_1.json is inherited as a synthetic cache but will be removed by the first weather tick.
 assert(fs.existsSync(path.join(v36,'weather_1.json')),'city weather cache not inherited');
 assert(fs.existsSync(path.join(v36,'.v36-initialized')),'V36 inheritance marker missing');
 for(const f of ['clock','power.sh','kindle_desk35.sh','.v35-initialized','desk35.log','weather_99.json','weather_1.tmp','private-note.txt','.v35-initialized']){
  assert(!fs.existsSync(path.join(v36,f)),'decoy inherited: '+f);
 }
 assert.deepEqual(order(r.body),scratchOrder,'inherited note sorting must match V35.1');
 assert(/^V 1 1$/m.test(r.body),'inherited city and pure-clock setting');
 assert(/^F 25 1$/m.test(r.body),'inherited focus statistics');
 const prefs=fs.readFileSync(path.join(v36,'prefs'),'utf8');
 assert.equal(prefs,scenario==='existing'?'2 0 2 1\n':'1 0 1 0\n');
 console.log(`PASS ${scenario}: notes order, prefs/plan, health, weather, city/pure and focus inherited byte-identically; desk35 read-only`+(scenario==='existing'?' (existing desk36 prefs wins)':''));
 if(scenario==='clean'){
  const beforeWrites=tree(v35);
  srev=Number(r.body.split('\n').find(x=>x.startsWith('S ')).split(' ')[1]);
  let k=bridge(v36,Buffer.from(`${PIN}\n${srev}\nK02\n\n`),rev,srev);assert.equal(k.status,200,k.body.slice(0,150));
  let rr=bridge(v36,Buffer.from(`${PIN}\n1\nR\n\n`),Number(k.body.split('\n')[0]),srev+1);assert(/^V 2 1$/m.test(rr.body));
  const first=rr.body.split('\n').find(x=>/^N /.test(x)),idx=first.split(' ')[1];
  const k2=bridge(v36,Buffer.from(`${PIN}\n${rr.body.split('\n')[0]}\nT${idx}1\n\n`),Number(rr.body.split('\n')[0]),srev+1);
  assert.equal(k2.status,200,k2.body.slice(0,200));
  assert.deepEqual(tree(v35),beforeWrites,'writes in V36 must not change V35.1');
  assert(fs.existsSync(path.join(v36,'place35.dat')));
  // Once marked, later source files are not copied; desk36 owns its data now.
  fs.writeFileSync(path.join(v35,'weather_2.json'),'{"late":"must-not-be-copied"}');
  const later=bridge(v36,Buffer.from(`${PIN}\n1\nR\n\n`),1,1);assert.equal(later.status,200);
  assert(!fs.existsSync(path.join(v36,'weather_2.json')),'marker must stop a second inheritance');
  console.log('PASS V36 city/note writes stay in desk36; V35.1 stays byte-identical; marker prevents later re-import');
 }
}

// Preserve the direct V34.2 fallback for a fresh machine that never installed V35.
{
 const docs=path.join(base,'fallback','documents');const v342=path.join(docs,'desk342'),v36=path.join(docs,'desk36');
 fs.mkdirSync(v342,{recursive:true});fs.mkdirSync(v36,{recursive:true});
 fs.writeFileSync(path.join(v342,'prefs'),'1 0 1 0\n');
 fs.writeFileSync(path.join(v342,'daily.dat'),'20810 4 8 60 7 0 1 2\n');
 const before=tree(v342);
 const res=bridge(v36,Buffer.from(`${PIN}\n1\nR\n\n`),1,1);assert.equal(res.status,200);
 assert.deepEqual(tree(v342),before,'V34.2 fallback source must stay byte-identical');
 assert(fs.existsSync(path.join(v36,'.v36-initialized'))&&fs.readFileSync(path.join(v36,'prefs'),'utf8')==='1 0 1 0\n');
 assert(!fs.existsSync(path.join(v36,'place35.dat')),'fallback gives no fabricated V35 settings');
 console.log('PASS V34.2 fallback when no desk35 exists; source remains read-only');
}
console.log('MIGRATE36 PASS');
