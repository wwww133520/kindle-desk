// V35 weather/city offline acceptance.
// - per-city request URL coordinates
// - valid result is committed only to the current city's cache
// - stale city / stale generation result is discarded (no cache, tmp removed)
// - failed/corrupt result never overwrites an existing cache
// - switching city while offline never displays the old city's weather
// All files are synthetic fixtures in tests/weather35-run; no device I/O.
const fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs'),exe=paths.exe('weather35_exec'),bridge=paths.exe('bridge'),PIN='582613';
const base=path.join(__dirname,'weather35-run');
fs.rmSync(base,{recursive:true,force:true});fs.mkdirSync(base,{recursive:true});
function mkdir(name){const d=path.join(base,name);fs.mkdirSync(d,{recursive:true});return d}
function exec(mode,args,dir){
 const r=cp.spawnSync(exe,[mode,...args],{cwd:dir,encoding:'utf8'});
 if(r.status!==0)throw new Error(`${mode} exit ${r.status}: ${r.stderr}\n${r.stdout}`);
 return r.stdout.trim();
}
function weatherJSON(temp){
 const bj=new Date(Date.now()+28800000);
 const start=Date.UTC(bj.getUTCFullYear(),bj.getUTCMonth(),bj.getUTCDate(),bj.getUTCHours())-2*3600000;
 const iso=ms=>new Date(ms).toISOString().slice(0,13)+':00';
 const hTemp=[],hCode=[],hRain=[],hTime=[];
 for(let i=0;i<168;i++){hTemp.push(temp+(i%3));hCode.push(1);hRain.push(i%50);hTime.push(iso(start+i*3600000));}
 const dMin=[],dMax=[],dCode=[],dTime=[];
 for(let i=0;i<7;i++){dMin.push(temp-2);dMax.push(temp+3);dCode.push(1);dTime.push(iso(start+i*86400000).slice(0,10));}
 return JSON.stringify({current:{temperature_2m:temp,weather_code:1,wind_speed_10m:5,wind_direction_10m:90},hourly:{temperature_2m:hTemp,weather_code:hCode,precipitation_probability:hRain,time:hTime},daily:{temperature_2m_min:dMin,temperature_2m_max:dMax,weather_code:dCode,time:dTime}});
}
function finish(dir,cur,gen,fc,fg,ok){return exec('finish',[String(cur),String(gen),String(fc),String(fg),String(ok)],dir).split(/\r?\n/).pop()}
// 1. Every city builds its own coordinate URL.
const u0=exec('url',['0'],base),u1=exec('url',['1'],base),u2=exec('url',['2'],base);
assert(u0.includes('latitude=34.204&longitude=117.284')&&u0.includes('timezone=Asia%2FShanghai'));
assert(u1.includes('latitude=31.304&longitude=120.595'));
assert(u2.includes('latitude=32.062&longitude=118.778'));
assert.notEqual(u0,u1);assert.notEqual(u1,u2);
console.log('PASS per-city Open-Meteo URL uses the selected city coordinates');
// 2. Valid current-city result commits to the readable cache.
let d=mkdir('commit');fs.writeFileSync(path.join(d,'xuzhou.tmp'),weatherJSON(21));
assert.equal(finish(d,0,0,0,0,1),'result=1 offline=0 city=0 gen=0');
assert(fs.existsSync(path.join(d,'xuzhou.json')));assert(!fs.existsSync(path.join(d,'xuzhou.tmp')));
console.log('PASS valid current-city result renamed to xuzhou.json, offline=0, tmp removed');
// 3. Corrupt/offline current result is not published.
d=mkdir('bad');fs.writeFileSync(path.join(d,'xuzhou.tmp'),'{"broken":');
assert.equal(finish(d,0,0,0,0,1),'result=1 offline=1 city=0 gen=0');
assert(!fs.existsSync(path.join(d,'xuzhou.json')));assert(!fs.existsSync(path.join(d,'xuzhou.tmp')));
console.log('PASS corrupt/offline result -> offline=1, no cache, tmp removed');
// 4. A request for the old city after switching is discarded entirely.
d=mkdir('stale-city');fs.writeFileSync(path.join(d,'weather_1.tmp'),weatherJSON(29));
assert.equal(finish(d,2,5,1,4,1),'result=0 offline=1 city=2 gen=5');
assert(!fs.existsSync(path.join(d,'weather_1.tmp')));assert(!fs.existsSync(path.join(d,'weather_1.json')));assert(!fs.existsSync(path.join(d,'weather_2.json')));
console.log('PASS old-city fetch discarded: no cache, tmp removed, current city unchanged');
// 5. Same city but an older generation (city switched away and back) is also stale.
d=mkdir('stale-gen');fs.writeFileSync(path.join(d,'weather_2.tmp'),weatherJSON(28));
assert.equal(finish(d,2,5,2,4,1),'result=0 offline=1 city=2 gen=5');
assert(!fs.existsSync(path.join(d,'weather_2.tmp')));assert(!fs.existsSync(path.join(d,'weather_2.json')));
console.log('PASS stale-generation fetch for same city discarded');
// 6. curl failure / invalid data never overwrite an existing same-city cache.
d=mkdir('keep');fs.writeFileSync(path.join(d,'weather_2.tmp'),weatherJSON(27));fs.writeFileSync(path.join(d,'weather_2.json'),'OLDCACHE');
assert.equal(finish(d,2,3,2,3,0),'result=1 offline=1 city=2 gen=3');
assert(!fs.existsSync(path.join(d,'weather_2.tmp')));assert.equal(fs.readFileSync(path.join(d,'weather_2.json'),'utf8'),'OLDCACHE');
console.log('PASS failed child/corrupt result preserves the existing cache and marks offline');
// 7. Create a real persisted config with city id 1 through api/bridge, then
//    compare rendered pixels for isolated cache scenarios.
const scratch=mkdir('scratch');
let r=cp.spawnSync(bridge,['1','1'],{cwd:scratch,input:`${PIN}\n1\nK01\n\n`,env:{...process.env,KD32_NOW:'1800000000'}});
assert.equal(r.status,0,r.stderr.toString());
const out=r.stdout.toString();assert(out.startsWith('200\n'),out.slice(0,300));assert(/\nV 1 0\n/.test(out));
const place=fs.readFileSync(path.join(scratch,'place35.dat'));
function scenario(name,files){const x=mkdir(name);fs.writeFileSync(path.join(x,'place35.dat'),place);for(const [f,v] of Object.entries(files))fs.writeFileSync(path.join(x,f),v);return x}
const A=scenario('A',{'xuzhou.json':weatherJSON(30)});
const B=scenario('B',{});
const C=scenario('C',{'xuzhou.json':weatherJSON(30),'weather_1.json':weatherJSON(12)});
const D=scenario('D',{'xuzhou.json':weatherJSON(30),'weather_1.json':weatherJSON(5)});
const UTC=String(Date.parse('2027-03-01T12:00:00+08:00')/1000);
function hash(dir,page){return exec('hash',[String(page),'0',UTC],dir)}
for(const page of [0,1]){
 const ha=hash(A,page),hb=hash(B,page),hc=hash(C,page),hd=hash(D,page);
 assert(ha.includes('city=1')&&hb.includes('city=1')&&hc.includes('city=1')&&hd.includes('city=1'));
 assert.equal(ha,hb,`page ${page}: selected city1 must not read xuzhou.json when its own cache is missing`);
 assert.notEqual(ha,hc,`page ${page}: weather_1.json must drive the selected city view`);
 assert.notEqual(hc,hd,`page ${page}: different weather_1.json data must change the view`);
 console.log(`PASS page ${page}: selected city cache isolation (old-city xuzhou.json ignored, own cache used)`);
}
// A config for the same city value produced identical rendered pixels; xuzhou
// default still reads xuzhou.json when no config exists.
const E=mkdir('E'),F=mkdir('F');
fs.writeFileSync(path.join(E,'xuzhou.json'),weatherJSON(30));fs.writeFileSync(path.join(F,'xuzhou.json'),weatherJSON(5));
assert.notEqual(hash(E,1),hash(F,1));
console.log('PASS default city 0 continues to read xuzhou.json (different data changes pixels)');
// City names for the device are Chinese catalog entries with 徐州 first.
const cities=JSON.parse(fs.readFileSync(path.join(paths.region,'cities.json'),'utf8'));
assert.equal(cities[0].name,'徐州');assert.equal(cities[0].region,'江苏');assert.equal(cities[1].name,'苏州');assert.equal(cities[59-1].name,'大同');
console.log(`PASS city catalog default=${cities[0].region}·${cities[0].name}, ${cities.length} entries`);
console.log('WEATHER35 PASS');
