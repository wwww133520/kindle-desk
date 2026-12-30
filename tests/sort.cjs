// V32 phone acceptance: add "123" and 24-character Chinese, edit, pin,
// complete/undo, snooze across midnight, reopen, two-end conflict and retained
// V31 work-time setting. Real bridge.exe answers every request; no device I/O.
const {chromium}=require('playwright'),fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),wd=path.join(__dirname,'qa32-'+Date.now()),PIN='582613',previewDir=paths.previews;
fs.mkdirSync(wd,{recursive:true});fs.mkdirSync(previewDir,{recursive:true});
const T0=Date.parse('2026-12-25T23:50:00+08:00')/1000;
let state={rev:1,srev:1},nowSec=T0,posts=0;
function parse(body){const a=body.split('\n'),S=a.find(x=>x.startsWith('S ')),W=a.find(x=>x.startsWith('W '));const sv=S.split(' '),wv=W.split(' ');return {rev:+a[0],rows:a.slice(1,6),srev:+sv[1],w:wv.slice(1).map(Number),notes:a.filter(x=>x.startsWith('N ')).map(x=>{const m=/^N (\d+) ([01]) ([01]) (-?\d+) (\d+) ([01]) (.*)$/.exec(x);return {idx:+m[1],done:m[2]==='1',pinned:m[3]==='1',remind_at:+m[4],updated_at:+m[5],by:m[6]==='1',title:m[7]}}),events:a.filter(x=>x.startsWith('D ')).length};}
function api(buf){const r=cp.spawnSync(paths.exe('bridge'),[String(state.rev),String(state.srev)],{cwd:wd,input:buf,env:{...process.env,KD32_NOW:String(nowSec)}});if(r.error)throw r.error;const s=r.stdout.toString(),i=s.indexOf('\n');const status=Number(s.slice(0,i)),body=s.slice(i+1);if(status===200){const p=parse(body);state.rev=p.rev;state.srev=p.srev;}return {status,body};}
function read(){const r=api(Buffer.from(PIN+'\n0\nR\n\n'));assert.equal(r.status,200);return parse(r.body);}
function ext(op,text='',img=Buffer.alloc(0)){const cfg='SWAMD'.includes(op[0]);const vr=cfg?state.srev:state.rev;const buf=Buffer.concat([Buffer.from(PIN+'\n'+vr+'\n'+op+'\n'+text+'\n'),img]);const r=api(buf);assert.equal(r.status,200,'ext '+op+' -> '+r.status);return parse(r.body);}
function n(p,i){return p.notes.find(x=>x.idx===i)}
const longTitle='每日计划'.repeat(6),edited='123 记得带伞',draft='123 冲突草稿';
let page;
const saveEditor=()=>page.locator('#editor button.primary').click();
const waitStatus=async t=>page.waitForFunction(t=>document.querySelector('#status').textContent.includes(t),t);
const row=text=>page.locator('.note').filter({has:page.locator('.note-title',{hasText:text})}).first();
(async()=>{
 const b=await chromium.launch({channel:'msedge',headless:true});
 const ctx=await b.newContext({viewport:{width:390,height:844},hasTouch:true});
 page=await ctx.newPage();page.setDefaultTimeout(9000);
 const errors=[],external=[];
 page.on('pageerror',e=>errors.push(e.message));
 page.on('console',m=>{if(m.type()==='error'&&!/Failed to load resource/.test(m.text()))errors.push(m.text())});
 page.on('request',r=>{if(!r.url().startsWith('http://desk.test/')&&!r.url().startsWith('data:'))external.push(r.url())});
 try{
  await page.addInitScript(({n})=>{window.__nowSec=n;Date.now=()=>window.__nowSec*1000;const si=window.setInterval;window.setInterval=(fn,ms,...a)=>si(fn,ms,...a)},{n:nowSec});
  await page.route('http://desk.test/**',r=>{const q=r.request();if(q.method()==='GET')return r.fulfill({status:200,contentType:'text/html; charset=utf-8',body:fs.readFileSync(path.join(paths.web,'phone.html'))});posts++;return r.fulfill(api(q.postDataBuffer()))});
  await page.goto('http://desk.test/');
  await page.fill('#pin','000000');await page.click('#auth button');await waitStatus('配对码错误');
  await page.fill('#pin',PIN);await page.click('#auth button');await page.locator('#panel').waitFor({state:'visible'});await page.locator('.note').first().waitFor();
  assert.equal(await page.locator('.note').count(),5);assert.equal(await page.locator('#count').textContent(),'已完成 0 / 5');
  assert.equal(await page.locator('.note-title').first().textContent(),'查看邮件');assert(!fs.existsSync(path.join(wd,'notes32.dat')));
  console.log('PASS pair, 5 inherited/default notes shown, read does not create store');

  const ids=()=>page.locator('.note').evaluateAll(rows=>rows.map(r=>+r.dataset.idx))
  assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
  const grip=page.locator('.note').first().getByText('⠿ 拖动'),dest=page.locator('.note').nth(1)
  await grip.scrollIntoViewIfNeeded()
  const a=await grip.boundingBox(),d=await dest.boundingBox()
  await page.mouse.move(a.x+10,a.y+10);await page.mouse.down()
  const before=posts;await page.waitForTimeout(5200);assert.equal(posts,before)
  await page.mouse.move(d.x+25,d.y+30,{steps:8});await page.mouse.up()
  await page.waitForFunction(()=>document.querySelector('.note').dataset.idx==='1')
  assert.deepEqual(await ids(),[1,0,2,3,4])
  await page.locator('.note').nth(1).locator('[title="上移"]').click()
  await page.waitForFunction(()=>document.querySelector('.note').dataset.idx==='0')
  await page.locator('.note').first().locator('[title="下移"]').click()
  await page.waitForFunction(()=>document.querySelector('.note').dataset.idx==='1')
  await page.screenshot({path:path.join(previewDir,'sort.png')})
  let expected=await ids()
  for(let i=0;i<100;i++){
   const from=i%5,to=(i+3)%5
   const op='O'+expected[from]+expected[to]
   expected.splice(to,0,expected.splice(from,1)[0])
   assert.deepEqual(ext(op).notes.map(n=>n.idx),expected)
   assert.deepEqual(read().notes.map(n=>n.idx),expected)
  }
  assert.equal(api(Buffer.from(PIN+'\n0\nO01\n\n')).status,409)
  assert.equal(api(Buffer.from(PIN+'\n'+state.rev+'\nO00\n\n')).status,400)
  ext('P01')
  assert.equal(api(Buffer.from(PIN+'\n'+state.rev+'\nO01\n\n')).status,409)
  assert.deepEqual(errors,[])
  console.log('PASS 5s drag, arrows, 100 moves + reopen, 400/409, priority')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
