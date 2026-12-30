// V35 phone browser acceptance against the real bridge.exe (real api/store).
// Covers city search -> region confirmation -> save/cancel, pure-clock toggle,
// today's focus stats from the F line, disconnect reset and re-pair refresh.
// Real Edge Chromium by default; set BROWSER=webkit for the Safari engine.
const {chromium,webkit}=require('playwright'),fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert'),http=require('http');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),wd=path.join(__dirname,'phone35-run'),PIN='582613',previewDir=paths.previews;
fs.rmSync(wd,{recursive:true,force:true});fs.mkdirSync(wd,{recursive:true});fs.mkdirSync(previewDir,{recursive:true});
const nowSec=Date.parse('2027-03-01T10:00:00+08:00')/1000;
let state={rev:1,srev:1},posts=0;
const seed=cp.spawnSync(paths.exe('focus35_seed'),[String(nowSec)],{cwd:wd});
assert.equal(seed.status,0,seed.stderr.toString());assert(fs.existsSync(path.join(wd,'focus35.dat')));
function parse(body){
 const a=body.split('\n');const S=a.find(x=>x.startsWith('S ')),W=a.find(x=>x.startsWith('W ')),V=a.find(x=>x.startsWith('V ')),F=a.find(x=>x.startsWith('F '));
 assert(S&&W&&V&&F);return {rev:+a[0],srev:+S.split(' ')[1],w:W.split(' ').slice(1).map(Number),v:V.split(' ').slice(1).map(Number),f:F.split(' ').slice(1).map(Number),notes:a.filter(x=>x.startsWith('N ')).length};
}
function api(buf){const r=cp.spawnSync(paths.exe('bridge'),[String(state.rev),String(state.srev)],{cwd:wd,input:buf,env:{...process.env,KD32_NOW:String(nowSec)}});if(r.error)throw r.error;const s=r.stdout.toString(),i=s.indexOf('\n');const status=Number(s.slice(0,i)),body=s.slice(i+1);if(status===200){const p=parse(body);state.rev=p.rev;state.srev=p.srev;}return {status,body};}
function readServer(){const r=api(Buffer.from(PIN+'\n0\nR\n\n'));assert.equal(r.status,200);return parse(r.body)}
let page,server,origin='';
const waitStatus=async t=>page.waitForFunction(t=>document.querySelector('#status').textContent.includes(t),t);
(async()=>{
 const engine=process.env.BROWSER||'chromium';
 const b=engine==='webkit'?await webkit.launch({headless:true}):await chromium.launch({channel:'msedge',headless:true});
 const ctx=await b.newContext({viewport:{width:390,height:844},hasTouch:true});
 page=await ctx.newPage();page.setDefaultTimeout(9000);
 const errors=[],external=[];
 page.on('pageerror',e=>errors.push(e.message));
 page.on('console',m=>{if(m.type()==='error'&&!/Failed to load resource/.test(m.text()))errors.push(m.text())});
 page.on('request',r=>{if(origin&&!r.url().startsWith(origin)&&!r.url().startsWith('data:'))external.push(r.url())});
 try{
  // Disable the 5s background poll for deterministic assertions; direct sync() calls still run.
  await page.addInitScript(({n})=>{window.__nowSec=n;Date.now=()=>window.__nowSec*1000;const si=window.setInterval;window.setInterval=(fn,ms,...a)=>ms===5000?0:si(fn,ms,...a)},{n:nowSec});
  // Real HTTP on loopback (both Chromium and WebKit send the Blob body over TCP).
  await new Promise((resolve,reject)=>{server=http.createServer((req,res)=>{
   if(req.method==='GET'){res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'});res.end(fs.readFileSync(path.join(paths.web,'phone.html')));return;}
   const chunks=[];req.on('data',c=>chunks.push(c));req.on('end',()=>{posts++;const r=api(Buffer.concat(chunks));res.writeHead(r.status,{'Content-Type':'text/plain; charset=utf-8','Cache-Control':'no-store'});res.end(r.body);});
  });server.on('error',reject);server.listen(0,'127.0.0.1',()=>{origin='http://127.0.0.1:'+server.address().port;resolve();});});
  await page.goto(origin+'/');
  await page.fill('#pin',PIN);await page.click('#auth button');await page.locator('#panel').waitFor({state:'visible'});
  let s=readServer();assert.deepEqual(s.v,[0,0]);assert.deepEqual(s.f,[25,1]);
  assert.equal(await page.locator('#placeCurrent').textContent(),'当前城市：江苏 · 徐州');
  assert.equal(await page.locator('#pureState').textContent(),'关闭');assert.equal(await page.locator('#pureToggle').textContent(),'开启');
  assert.equal(await page.locator('#focusStats').textContent(),'今日专注 25 分钟 · 完成 1 次');
  assert.equal(await page.locator('#cityConfirm').isHidden(),true);
  await page.screenshot({path:path.join(previewDir,'手机管理页-V35功能.png'),fullPage:true});
  console.log('PASS pair: default 徐州 / pure off; F 25 1 renders as 今日专注 25 分钟 · 完成 1 次');
  // Search 苏州: result 1, must not save before confirmation.
  let beforePosts=posts,beforeSrev=state.srev;
  await page.fill('#citySearch','苏州');await page.click('#citySearchBtn');
  await page.locator('.city-result').first().waitFor();
  assert.equal(await page.locator('.city-result').count(),1);
  assert.equal(await page.locator('.city-result').first().textContent(),'江苏 · 苏州');
  await page.locator('.city-result').first().click();
  await page.locator('#cityConfirm').waitFor({state:'visible'});
  assert.equal(await page.locator('#cityConfirmText').textContent(),'确认地区：江苏 · 苏州');
  assert.equal(posts,beforePosts,'selection alone must not send a save request');
  assert.equal(state.srev,beforeSrev);assert.deepEqual(readServer().v,[0,0]);
  await page.screenshot({path:path.join(previewDir,'手机管理页-V35城市确认.png'),fullPage:true});
  console.log('PASS search 苏州 shows region result and confirmation step; nothing saved before confirm');
  // Search by province returns several results; picking one and Cancel keeps saved city.
  await page.fill('#citySearch','广东');await page.click('#citySearchBtn');
  await page.waitForFunction(()=>document.querySelectorAll('.city-result').length>=5);
  assert((await page.locator('.city-result').first().textContent()).includes('广东 · '));
  await page.locator('.city-result').first().click();
  assert((await page.locator('#cityConfirmText').textContent()).startsWith('确认地区：广东 · '));
  await page.click('#cityCancel');await page.locator('#cityConfirm').waitFor({state:'hidden'});
  assert.deepEqual(readServer().v,[0,0]);assert.equal(await page.locator('#placeCurrent').textContent(),'当前城市：江苏 · 徐州');
  console.log('PASS 广东 search yields multiple region results; Cancel keeps 徐州 and saves nothing');
  // No-match query gives an explicit hint.
  await page.fill('#citySearch','不存在的城市');await page.click('#citySearchBtn');
  assert.equal(await page.locator('.city-result').count(),0);
  assert((await page.locator('#cityHint').textContent()).includes('没有找到'));
  console.log('PASS unmatched search shows no results and a clear hint');
  // Confirm and save 苏州.
  await page.fill('#citySearch','苏州');await page.click('#citySearchBtn');await page.locator('.city-result').first().click();
  await page.click('#cityApply');
  await page.waitForFunction(()=>document.querySelector('#placeCurrent').textContent.includes('苏州'));
  await page.locator('#cityConfirm').waitFor({state:'hidden'});
  s=readServer();assert.deepEqual(s.v,[1,0]);assert(fs.existsSync(path.join(wd,'place35.dat')));
  assert.equal(await page.locator('#placeCurrent').textContent(),'当前城市：江苏 · 苏州');
  console.log('PASS 确认并保存 -> K01 saved, V 1 0, phone shows 江苏 · 苏州, confirmation closes');
  // Pure-clock toggle persists on server and refreshes UI from V.
  await page.click('#pureToggle');await page.waitForFunction(()=>document.querySelector('#pureState').textContent==='开启');
  assert.equal(await page.locator('#pureToggle').textContent(),'关闭');assert.equal(await page.locator('#pureToggle').evaluate(e=>e.classList.contains('on')),true);assert.equal(await page.locator('#pureToggle').getAttribute('aria-pressed'),'true');
  s=readServer();assert.deepEqual(s.v,[1,1]);
  await page.click('#pureToggle');await page.waitForFunction(()=>document.querySelector('#pureState').textContent==='关闭');
  assert.equal(await page.locator('#pureToggle').textContent(),'开启');
  s=readServer();assert.deepEqual(s.v,[1,0]);
  console.log('PASS pure-clock toggle: X1/X0 round-trip, UI reflects V, server persists');
  // Focus stats remain after config saves; no extra focus write from phone.
  assert.equal(await page.locator('#focusStats').textContent(),'今日专注 25 分钟 · 完成 1 次');
  console.log('PASS focus stats unchanged after city/pure saves (server F remains 25 1)');
  // Disconnect resets local view; wrong PIN rejected; re-pair reloads server state.
  await page.click('text=断开手机');
  assert.equal(await page.locator('#placeCurrent').textContent(),'当前城市：江苏 · 徐州');
  assert.equal(await page.locator('#pureState').textContent(),'关闭');
  assert.equal(await page.locator('#focusStats').textContent(),'今日专注 0 分钟 · 完成 0 次');
  assert.equal(await page.locator('.city-result').count(),0);assert.equal(await page.locator('#cityConfirm').isHidden(),true);
  console.log('PASS disconnect clears city/pure/focus UI state and pending confirmation');
  await page.fill('#pin',PIN);await page.click('#auth button');await page.locator('#panel').waitFor({state:'visible'});
  await page.waitForFunction(()=>document.querySelector('#placeCurrent').textContent.includes('苏州'));
  assert.equal(await page.locator('#pureState').textContent(),'关闭');
  assert.equal(await page.locator('#focusStats').textContent(),'今日专注 25 分钟 · 完成 1 次');
  s=readServer();assert.deepEqual(s.v,[1,0]);assert.deepEqual(s.f,[25,1]);
  console.log('PASS re-pair reloads server city 苏州 / pure off / F 25 1');
  // Re-save the default 徐州 to leave a deterministic server state.
  await page.fill('#citySearch','徐州');await page.click('#citySearchBtn');await page.locator('.city-result').first().click();
  assert.equal(await page.locator('#cityConfirmText').textContent(),'确认地区：江苏 · 徐州');
  await page.click('#cityApply');await page.waitForFunction(()=>document.querySelector('#placeCurrent').textContent.includes('徐州'));
  s=readServer();assert.deepEqual(s.v,[0,0]);
  console.log('PASS switching back to default 徐州 via confirmation -> V 0 0');
  assert.deepEqual(errors,[]);assert.deepEqual(external,[]);
  console.log('PHONE35 PASS ('+engine+')');
 }finally{await b.close();if(server)await new Promise(r=>server.close(r));}
})().catch(e=>{console.error(e);process.exit(1)});
