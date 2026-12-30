import fs from 'node:fs';
if(process.versions.icu!=='78.3')throw Error('Expected ICU 78.3 for Chinese lunar conversion');
const fmt=new Intl.DateTimeFormat('en-u-ca-chinese',{month:'numeric',day:'numeric',timeZone:'Asia/Shanghai'});
if(fmt.resolvedOptions().calendar!=='chinese')throw Error('Chinese calendar unavailable');
const values=[];
for(let t=Date.UTC(2025,0,1,4);t<Date.UTC(2041,0,1);t+=86400000){
 // Node 24.22.3 / ICU 78.3. New moon calendar checks:
 // https://www.hko.gov.hk/en/gts/time/calendar/pdf/files/2027e.pdf
 // https://www.hko.gov.hk/en/gts/time/calendar/pdf/files/2030e.pdf
 const day=t=>new Date(t).toISOString().slice(0,10);
 if(day(t)>='2027-02-06'&&day(t)<'2027-03-08'){
   values.push(32+1+(t-Date.UTC(2027,1,6,4))/86400000);continue;
 }
 if(day(t)==='2030-02-02'){values.push(12*32+30);continue;}
 if(day(t)>='2030-02-03'&&day(t)<'2030-03-04'){
   values.push(32+1+(t-Date.UTC(2030,1,3,4))/86400000);continue;
 }
 const p=Object.fromEntries(fmt.formatToParts(t).map(x=>[x.type,x.value]));
 const m=parseInt(p.month),d=Number(p.day);
 if(!(m>=1&&m<=12&&d>=1&&d<=30))throw Error('date');
 values.push((m+(p.month.endsWith('bis')?16:0))*32+d);
}
if(values.length!==5844)throw Error('calendar length');
fs.writeFileSync(new URL('../config/regions/cn/lunar.h',import.meta.url),'static const unsigned short lunar[]={'+values.join(',')+'};\n');
