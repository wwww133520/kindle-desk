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
  await page.addInitScript(({n})=>{window.__nowSec=n;Date.now=()=>window.__nowSec*1000;const si=window.setInterval;window.setInterval=(fn,ms,...a)=>ms===5000?0:si(fn,ms,...a)},{n:nowSec});
  await page.route('http://desk.test/**',r=>{const q=r.request();if(q.method()==='GET')return r.fulfill({status:200,contentType:'text/html; charset=utf-8',body:fs.readFileSync(path.join(paths.web,'phone.html'))});posts++;return r.fulfill(api(q.postDataBuffer()))});
  await page.goto('http://desk.test/');
  await page.fill('#pin','000000');await page.click('#auth button');await waitStatus('配对码错误');
  await page.fill('#pin',PIN);await page.click('#auth button');await page.locator('#panel').waitFor({state:'visible'});await page.locator('.note').first().waitFor();
  assert.equal(await page.locator('.note').count(),5);assert.equal(await page.locator('#count').textContent(),'已完成 0 / 5');
  assert.equal(await page.locator('.note-title').first().textContent(),'查看邮件');assert(!fs.existsSync(path.join(wd,'notes32.dat')));
  console.log('PASS pair, 5 inherited/default notes shown, read does not create store');
  // ---- phone sends 123 ----
  await page.click('#addNote');await page.locator('#editor').waitFor({state:'visible'});await page.fill('#label','123');
  const ink=await page.evaluate(()=>{const c=document.querySelector('#preview'),d=c.getContext('2d').getImageData(0,0,c.width,c.height).data;let k=0;for(let i=0;i<d.length;i+=4)if(d[i]<145)k++;return k});
  assert(ink>30,'123 canvas should have ink');await saveEditor();await page.locator('#editor').waitFor({state:'hidden'});await page.waitForFunction(()=>document.querySelectorAll('.note').length===6);
  let s=read();assert.equal(n(s,5).title,'123');assert.equal(await page.locator('.note-title').first().textContent(),'123');assert.equal(await page.locator('#count').textContent(),'已完成 0 / 6');
  console.log('PASS phone sends "123" through 960x56 canvas bitmap, appears first');
  // ---- long Chinese title ----
  await page.click('#addNote');await page.fill('#label',longTitle);await saveEditor();await page.locator('#editor').waitFor({state:'hidden'});await page.waitForFunction(()=>document.querySelectorAll('.note').length===7);
  s=read();assert.equal(n(s,6).title,longTitle);assert.equal(Array.from(longTitle).length,24);assert((await page.locator('.note-title').allTextContents()).includes(longTitle));
  console.log('PASS phone sends 24-character Chinese title, complete bitmap accepted');
  // ---- reject 25th character client-side, no POST/file change ----
  let before=posts,bfile=fs.readFileSync(path.join(wd,'notes32.dat'));await page.click('#addNote');await page.fill('#label',longTitle+'超');await waitStatus('文字过长，请缩短');await saveEditor();await waitStatus('请输入不超过 24 个字符的内容');assert.equal(posts,before);assert(fs.readFileSync(path.join(wd,'notes32.dat')).equals(bfile));
  await page.locator('#editor').getByRole('button',{name:'取消',exact:true}).click();await page.locator('#panel').waitFor({state:'visible'});assert.equal(await page.locator('.note').count(),7);
  console.log('PASS overlong 25th character rejected client-side without request/write');
  // ---- edit 123 ----
  await page.locator('.note').filter({hasText:'123'}).locator('.note-title').click();await page.locator('#editor').waitFor({state:'visible'});assert.equal(await page.locator('#label').inputValue(),'123');await page.fill('#label',edited);await saveEditor();await page.locator('#editor').waitFor({state:'hidden'});await page.waitForFunction(t=>[...document.querySelectorAll('.note-title')].some(x=>x.textContent===t),edited);
  s=read();assert.equal(n(s,5).title,edited);assert.equal(await row(edited).locator('.note-title').textContent(),edited);
  console.log('PASS edit Chinese note from phone, state persisted');
  // ---- pin long note ----
  await row(longTitle).locator('button[data-action="pin"]').click();await page.waitForFunction(t=>document.querySelector('.note-title')?.textContent===t,longTitle);
  s=read();assert(n(s,6).pinned);assert.equal(await row(longTitle).locator('.note-meta').textContent().then(x=>x.includes('已置顶')),true);assert.equal(await page.locator('.note-title').first().textContent(),longTitle);
  console.log('PASS pin moves note to top and shows state');
  // ---- complete / undo from phone ----
  await row(edited).locator('button[data-action="toggle"]').click();await page.waitForFunction(()=>document.querySelector('#count').textContent==='已完成 1 / 7');
  s=read();assert(n(s,5).done);assert.equal(n(s,5).remind_at,0);assert.equal(await row(edited).evaluate(e=>e.classList.contains('done')),true);
  await row(edited).locator('button[data-action="toggle"]').click();await page.waitForFunction(()=>document.querySelector('#count').textContent==='已完成 0 / 7');s=read();assert(!n(s,5).done);
  console.log('PASS phone completes and un-completes a note; count and server state sync');
  // ---- snooze at 23:50 for 00:00 next day and cross-day state ----
  await row(longTitle).locator('button[data-action="snooze"]').click();await page.waitForFunction(t=>[...document.querySelectorAll('.note-meta')].some(x=>x.textContent.includes('提醒 12-26 00:00')),null);
  s=read();assert.equal(n(s,6).remind_at,T0+600);assert(n(s,6).pinned);
  nowSec=Date.parse('2026-12-25T23:59:00+08:00')/1000;await page.evaluate(n=>{window.__nowSec=n},nowSec);await page.getByRole('button',{name:'刷新',exact:true}).click();await waitStatus('已同步');
  assert(await row(longTitle).locator('.note-meta').textContent().then(x=>x.includes('提醒 12-26 00:00')&&!x.includes('已提醒 ')),'23:59 should still be a future reminder');
  nowSec=Date.parse('2026-12-26T00:00:05+08:00')/1000;await page.evaluate(n=>{window.__nowSec=n},nowSec);await page.getByRole('button',{name:'刷新',exact:true}).click();await page.waitForFunction(t=>[...document.querySelectorAll('.note-meta')].some(x=>x.textContent.includes('已提醒 12-26 00:00'))&&document.querySelector('#status').textContent.startsWith('已同步'),null);
  s=read();assert.equal(s.rev,state.rev);assert.equal(n(s,6).remind_at,T0+600);assert(!n(s,6).done);
  console.log('PASS phone "稍后提醒" at 23:50 becomes due at next civil day 00:00; state persists across midnight');
  // ---- disconnect / re-pair (new JS state reloads from device store) ----
  await page.getByRole('button',{name:'断开手机',exact:true}).click();await page.locator('#auth').waitFor({state:'visible'});await page.fill('#pin',PIN);await page.click('#auth button');await page.locator('#panel').waitFor({state:'visible'});await page.waitForFunction(()=>document.querySelectorAll('.note').length===7);
  assert.equal(await page.locator('.note-title').first().textContent(),longTitle);assert(await row(longTitle).locator('.note-meta').textContent().then(x=>x.includes('已置顶')&&x.includes('已提醒 12-26 00:00')));assert.equal(await row(edited).locator('.note-title').textContent(),edited);
  console.log('PASS disconnect/re-pair reloads 7 persisted notes, pin and cross-day reminder');
  // ---- two-end conflict: device changes rev while phone editor holds draft ----
  await row(edited).locator('.note-title').click();await page.locator('#editor').waitFor({state:'visible'});await page.fill('#label',draft);
  let beforeRev=state.rev;ext('P01');assert.equal(state.rev,beforeRev+1);let externalFile=fs.readFileSync(path.join(wd,'notes32.dat'));posts++;
  await saveEditor();await waitStatus('清单有变化，请取消编辑并刷新后重试');assert.equal(await page.locator('#editor').isVisible(),true);assert.equal(await page.locator('#label').inputValue(),draft);
  s=read();assert.equal(n(s,5).title,edited);assert(fs.readFileSync(path.join(wd,'notes32.dat')).equals(externalFile));
  await page.locator('#editor').getByRole('button',{name:'取消',exact:true}).click();await page.locator('#panel').waitFor({state:'visible'});await page.waitForFunction(()=>[...document.querySelectorAll('.note-meta')].some(x=>x.textContent.includes('已置顶')));assert.equal(await row(edited).locator('.note-title').textContent(),edited);
  console.log('PASS two-end conflict -> 409 preserves draft and device revision; cancel refreshes external pin state');
  // ---- device-side completion reaches phone on refresh ----
  ext('T51');await page.getByRole('button',{name:'刷新',exact:true}).click();await page.waitForFunction(()=>document.querySelector('#count').textContent==='已完成 1 / 7');assert(await row(edited).evaluate(e=>e.classList.contains('done')));assert.equal(await row(edited).locator('.note-meta').textContent().then(x=>x.includes('已完成')),true);
  console.log('PASS device/API completion is reflected in phone list and count');
  // ---- retained V31 work-time setting UI ----
  let nsrev=state.srev;await page.fill('#workStart','09:00');await page.fill('#workEnd','18:00');await page.fill('#workLunchStart','12:00');await page.fill('#workLunchEnd','13:00');await page.click('#work button.primary');await page.waitForFunction(()=>document.querySelector('#status').textContent.startsWith('已同步')&&document.querySelector('#workStart').value==='09:00');
  s=read();assert.equal(s.srev,nsrev+1);assert.deepEqual(s.w,[540,1080,720,780]);assert.equal(n(s,5).title,edited);assert.equal(n(s,5).done,true);
  await page.fill('#workStart','08:30');await page.fill('#workEnd','17:30');await page.fill('#workLunchStart','12:00');await page.fill('#workLunchEnd','13:30');await page.click('#work button.primary');await page.waitForFunction(()=>document.querySelector('#status').textContent.startsWith('已同步')&&document.querySelector('#workStart').value==='08:30');
  s=read();assert.deepEqual(s.w,[510,1050,720,810]);
  console.log('PASS V31 work-time form still saves independently (srev only) and restores defaults');
  // final screenshot of the rich state
  await page.screenshot({path:path.join(previewDir,'手机管理页-V34便签.png'),fullPage:true});
  assert.deepEqual(errors,[]);assert.deepEqual(external,[]);
  console.log('QA32 PASS');
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
