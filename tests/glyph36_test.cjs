// V36 glyph coverage + width acceptance. The table must come from the pinned
// open-source Noto font pipeline; all configured UI characters, all configured
// city names at their render sizes, and button-width clearances are checked.
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const root=path.resolve(__dirname,'..'),paths=require('./paths.cjs');
const glyphPath=path.join(paths.generated,'glyph.h');
const src=fs.readFileSync(glyphPath,'utf8');
assert(src.includes('Noto Sans CJK SC'),'glyph.h must record open-source Noto font provenance');
const start=src.indexOf('static const Glyph glyphs[]={');assert(start>=0);
const entries=[...src.slice(start).matchAll(/\{(\d+),(\d+),(\d+),(\d+),(\d+)\}/g)];
assert(entries.length>100,'glyph table parsed');
const widths=new Map(entries.map(m=>[m[1]+':'+m[2],Number(m[3])]));
const have=new Set(widths.keys());

const coverage=JSON.parse(fs.readFileSync(paths.file('config','glyph-coverage.json'),'utf8'));
let missing=0;
for(const [size,text] of Object.entries(coverage.charsBySize)){
  const miss=[...new Set([...text].filter(ch=>!have.has(size+':'+ch.codePointAt(0))))];
  if(miss.length){missing++;console.error('size '+size+' missing: '+miss.join(' '));}
  else console.log('PASS size '+size+': '+new Set([...text]).size+' configured characters present');
}
assert.equal(missing,0,'missing glyphs: '+missing+' groups');

const cities=JSON.parse(fs.readFileSync(path.join(paths.region,'cities.json'),'utf8'));
assert.equal(cities.length,59,'expected the V35.1 city catalogue');
for(const size of [28,46]){
  const required=[...new Set(cities.flatMap(c=>[...(c.name+c.region)]))];
  const miss=required.filter(ch=>!have.has(size+':'+ch.codePointAt(0)));
  assert.deepEqual(miss,[],'city glyphs missing at '+size);
  console.log('PASS all '+cities.length+' city names/regions present at size '+size);
}

// Every direct literal draw call must have a glyph at its requested size.
const coreDir=path.join(paths.root,'src','core');
let literalCalls=0,literalMissing=[];
for(const file of fs.readdirSync(coreDir).filter(f=>f.endsWith('.h'))){
  const body=fs.readFileSync(path.join(coreDir,file),'utf8');
  for(const m of body.matchAll(/\btext\(\s*[^,\n]+,\s*[^,\n]+,\s*(\d+)\s*,\s*L"([^"\n]*)"\s*\)/g)){
    literalCalls++;
    for(const ch of m[2]){
      if(!have.has(m[1]+':'+ch.codePointAt(0)))literalMissing.push(file+' '+m[1]+' '+JSON.stringify(ch));
    }
  }
}
assert.deepEqual(literalMissing,[],'direct text() literals without glyphs');
console.log('PASS '+literalCalls+' direct text() string literals have glyph entries');

const buttonSpec=JSON.parse(fs.readFileSync(paths.file('config','button-widths.json'),'utf8'));
for(const b of buttonSpec.labels){
  let width=0;
  for(const ch of b.text){const w=widths.get(b.size+':'+ch.codePointAt(0));assert(w!==undefined,`${b.name}: missing ${ch} at ${b.size}`);width+=w;}
  assert(width<=b.available,`${b.name}: "${b.text}" width ${width} > available ${b.available}`);
  console.log(`PASS width ${b.size}: "${b.text}" ${width}/${b.available} (${b.name})`);
}

const fontManifest=JSON.parse(fs.readFileSync(path.join(paths.fonts,'font-manifest.json'),'utf8'));
for(const role of ['regular','bold']){
  const f=path.join(root,fontManifest.fonts[role].file);
  const h=crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
  assert.equal(h.toLowerCase(),fontManifest.fonts[role].sha256.toLowerCase(),'font hash '+role);
}
const generator=fs.readFileSync(paths.file('tools','generate-glyphs.py'),'utf8');
const forbiddenFonts=new RegExp('bahn'+'schrift|ms'+'yh|C:[/\\\\]Windows','i');
assert(!forbiddenFonts.test(generator),'Windows font path remains in generator');
console.log('PASS font hashes and no Windows-only font reference in generator');
console.log('GLYPH36 PASS');
