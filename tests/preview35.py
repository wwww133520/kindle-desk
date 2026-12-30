"""Build a private V35 fixture and render native previews (no device data)."""
import datetime,os,pathlib,struct,subprocess,sys,json
from PIL import Image,ImageDraw,ImageFont
ROOT=pathlib.Path(__file__).resolve().parent.parent
BIN=ROOT/'build'/'test-bin'
FIX=ROOT/'build'/'preview35-fixture'
OUT=ROOT/'build'/'previews'
FIX.mkdir(parents=True,exist_ok=True)
OUT.mkdir(parents=True,exist_ok=True)
for p in FIX.glob('*'):
    if p.is_file(): p.unlink()
EXE=str(BIN/'check.exe')

def ts(s): return int(datetime.datetime.fromisoformat(s+'+08:00').timestamp())
def fnv(b):
    h=2166136261
    for x in b: h=((h^x)*16777619)&0xffffffff
    return h
def place(city,pure):
    head=struct.pack('<8sIIII',b'KD35PLAC',1,city,pure,0)[:20]
    data=struct.pack('<8sIIII',b'KD35PLAC',1,city,pure,0)
    data=data[:20]+struct.pack('<I',fnv(data[:20]))
    (FIX/'place35.dat').write_bytes(data)
def weather(city=1,temp=21,lo=17,hi=24):
    days=[(datetime.date(2027,3,1)+datetime.timedelta(days=i)).isoformat() for i in range(7)]
    doc={'current':{'temperature_2m':temp,'weather_code':1,'wind_speed_10m':12,'wind_direction_10m':90},
         'daily':{'time':days,'temperature_2m_min':[lo+i%3 for i in range(7)],'temperature_2m_max':[hi+i%3 for i in range(7)],'weather_code':[1,2,3,2,1,1,2]}}
    fname='xuzhou.json' if city==0 else 'weather_%d.json'%city
    (FIX/fname).write_text(json.dumps(doc,separators=(',',':')),encoding='utf-8')
    m=ts('2027-03-01T12:30')
    os.utime(FIX/fname,(m,m))
def frame(date,page,style,name,extra=None):
    t=ts(date)
    args=[EXE,str(t),str(page),str(style)]
    if extra is not None: args.append(extra)
    data=subprocess.check_output(args,cwd=FIX,env={**os.environ,'KD32_NOW':str(t)})
    im=Image.new('1',(1448,1072),255);d=ImageDraw.Draw(im)
    for x,y,w,h in struct.iter_unpack('<HHHH',data):
        assert x+w<=1072 and y+h<=1448,(x,y,w,h)
        d.rectangle((y,1072-x-w,y+h-1,1071-x),fill=0)
    im.save(OUT/(name+'.png'))
    print('wrote',name+'.png')
    return im
# 1-2: city 苏州 selected, weather cache for that city only.
place(1,0);weather(1,21,17,24)
frame('2027-03-01T12:30',0,0,'V35-首页-苏州')
frame('2027-03-01T12:30',1,0,'V35-天气页-苏州')
# 3: QR management screen.
frame('2027-03-01T12:30',3,0,'V35-待办页-扫码管理','manage')
# 4: selected city pure clock after work.
place(1,1)
frame('2027-03-01T18:30',0,0,'V35-下班纯时钟')
# 5: rest day (recorded holiday weekend) pure clock.
frame('2027-01-02T10:00',0,0,'V35-休息日纯时钟')
# 6: settings page with the offline pure toggle visible (during work, so not overridden).
frame('2027-03-01T10:00',5,0,'V35-设置页-下班纯钟')
# 7: focus page with today's statistics from focus35.dat.
if (FIX/'focus35.dat').exists(): (FIX/'focus35.dat').unlink()
seed=BIN/'focus35_seed.exe'
r=subprocess.run([str(seed),str(ts('2027-03-01T10:00'))],cwd=FIX,check=True,capture_output=True)
print(r.stdout.decode(errors='replace').strip())
frame('2027-03-01T10:00',6,0,'V35-专注页-今日统计')
if (FIX/'focus35.dat').exists(): (FIX/'focus35.dat').unlink()
# Contact sheet.
names=['V35-首页-苏州','V35-天气页-苏州','V35-待办页-扫码管理','V35-下班纯时钟','V35-休息日纯时钟','V35-专注页-今日统计']
W,H=724,536
label_h=32
sheet=Image.new('RGB',(W*2+18,H*3+label_h*3+18),(230,230,230))
draw=ImageDraw.Draw(sheet)
font=ImageFont.truetype(str(ROOT/'fonts'/'NotoSansCJKsc-Regular.otf'),21)
for i,name in enumerate(names):
    im=Image.open(OUT/(name+'.png')).convert('RGB').resize((W,H))
    col=i%2;row=i//2;x=6+col*(W+6);y=6+row*(H+label_h)
    sheet.paste(im,(x,y))
    draw.text((x+6,y+H+3),name.replace('V35-',''),fill=(20,20,20),font=font)
sheet.save(OUT/'V35-界面预览-六格.png')
print('wrote V35-界面预览-六格.png')
