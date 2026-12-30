/*
 * Kindle Desk V35 focus timer + daily statistics.
 *
 * focus35.dat is a separate atomic, checksummed file (daily.dat keeps its
 * eight-field health format untouched).  Elapsed focus time is credited only
 * while RUNNING, split at Beijing civil-day boundaries, and never while
 * PAUSED.  Early "end" credits elapsed minutes but does not increment the
 * completion count.  A completion increments the count exactly once, even if
 * the device is restarted around the finish time.
 */
enum FocusState { READY, RUNNING, PAUSED, FINISHED };
#include <stddef.h>
#define KD35_FOCUS_FILE "focus35.dat"
#define KD35_FOCUS_MAGIC "KD35FOC"
#define KD35_FOCUS_VERSION 1u
#define KD35_FOCUS_HISTORY 16

typedef struct { int32_t day, seconds, sessions; } FocusDay;
typedef struct {
 char magic[8];
 uint32_t version, state, duration, hist_count;
 int64_t remaining_ms, finish_wall, last_wall;
 FocusDay hist[KD35_FOCUS_HISTORY];
 uint32_t checksum;
} FocusDisk;

static enum FocusState focus_state;
static int duration_minutes=25, focus_display=25;
static long long remaining_ms, finish_ms, focus_now;
static int64_t focus_finish_wall, focus_last_wall;
static FocusDay focus_hist[KD35_FOCUS_HISTORY];
static int focus_hist_n;
static int focus_loaded;
static int64_t focus_last_save_wall;
static int focus_seen_min=-1, focus_seen_sess=-1;

static int focus_day_of(int64_t wall){return (int)((wall+KD_REGION_TZ_OFFSET_SECONDS)/86400);}
static int focus_hist_index(int day){
 for(int i=0;i<focus_hist_n;i++)if(focus_hist[i].day==day)return i;
 return -1;
}
static void focus_hist_add(int day,int seconds,int sessions){
 if(seconds<=0&&sessions<=0)return;
 int i=focus_hist_index(day);
 if(i<0){
  if(focus_hist_n>=KD35_FOCUS_HISTORY){
   memmove(&focus_hist[0],&focus_hist[1],sizeof(FocusDay)*(KD35_FOCUS_HISTORY-1));
   focus_hist_n=KD35_FOCUS_HISTORY-1;
  }
  int pos=0;while(pos<focus_hist_n&&focus_hist[pos].day<day)pos++;
  for(int j=focus_hist_n;j>pos;j--)focus_hist[j]=focus_hist[j-1];
  focus_hist[pos]=(FocusDay){day,0,0};focus_hist_n++;i=pos;
 }
 long long s=(long long)focus_hist[i].seconds+seconds;
 if(s>86400LL*30)s=86400LL*30; /* guard corrupt/absurd histories */
 focus_hist[i].seconds=(int32_t)s;
 if(sessions>0)focus_hist[i].sessions+=sessions;
}
/* Credit [from,to) epoch seconds, splitting exactly at Beijing midnights. */
static void focus_credit(int64_t from,int64_t to){
 if(from<0)from=0;
 while(from<to){
  int day=focus_day_of(from);
  int64_t end=(int64_t)(day+1)*86400-KD_REGION_TZ_OFFSET_SECONDS;
  if(end>to)end=to;
  if(end>from)focus_hist_add(day,(int)(end-from),0);
  from=end;
 }
}
static int focus_day_minutes(int day){
 int i=focus_hist_index(day);return i<0?0:focus_hist[i].seconds/60;
}
static int focus_day_sessions(int day){
 int i=focus_hist_index(day);return i<0?0:focus_hist[i].sessions;
}
static int focus_today_minutes(void){return focus_day_minutes(focus_day_of((int64_t)note_now()));}
static int focus_today_sessions(void){return focus_day_sessions(focus_day_of((int64_t)note_now()));}

static void focus_defaults(void){
 focus_state=READY;duration_minutes=25;focus_display=25;
 remaining_ms=duration_minutes*60000LL;finish_ms=focus_now;
 focus_finish_wall=focus_last_wall=0;focus_hist_n=0;memset(focus_hist,0,sizeof focus_hist);
}
static int focus_save(void){
 FocusDisk d;memset(&d,0,sizeof d);memcpy(d.magic,KD35_FOCUS_MAGIC,8);
 d.version=KD35_FOCUS_VERSION;d.state=(uint32_t)focus_state;d.duration=(uint32_t)duration_minutes;
 d.hist_count=(uint32_t)focus_hist_n;d.remaining_ms=remaining_ms;d.finish_wall=focus_finish_wall;d.last_wall=focus_last_wall;
 for(int i=0;i<focus_hist_n;i++)d.hist[i]=focus_hist[i];
 d.checksum=kd_fnv(&d,offsetof(FocusDisk,checksum));
 FILE*f=fopen("focus35.tmp","wb");if(!f)return 0;
 int ok=fwrite(&d,sizeof d,1,f)==1;
 if(ok&&fflush(f))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(f)))ok=0;
#endif
 if(fclose(f)||!ok){remove("focus35.tmp");return 0;}
 if(rename("focus35.tmp",KD35_FOCUS_FILE)){remove("focus35.tmp");return 0;}
 return 1;
}
static void focus_boot(long long ms){
 focus_now=ms;focus_defaults();
 FILE*f=fopen(KD35_FOCUS_FILE,"rb");
 if(f){
  FocusDisk d;int ok=fread(&d,sizeof d,1,f)==1;fclose(f);
  if(ok&&!memcmp(d.magic,KD35_FOCUS_MAGIC,8)&&d.version==KD35_FOCUS_VERSION&&d.state<=(uint32_t)FINISHED&&
     d.duration>=1&&d.duration<=180&&d.hist_count<=KD35_FOCUS_HISTORY&&
     d.checksum==kd_fnv(&d,offsetof(FocusDisk,checksum))){
   int valid=1;
   for(unsigned i=0;i<d.hist_count;i++){
    if(d.hist[i].day<10000||d.hist[i].day>50000||d.hist[i].seconds<0||d.hist[i].seconds>86400*30||d.hist[i].sessions<0)valid=0;
    if(i&&d.hist[i].day<=d.hist[i-1].day)valid=0;
   }
   if(d.state==(uint32_t)RUNNING&&(d.finish_wall<=0||d.last_wall<=0||d.remaining_ms<=0))valid=0;
   if(valid){
    focus_state=(enum FocusState)d.state;duration_minutes=(int)d.duration;remaining_ms=d.remaining_ms;
    focus_finish_wall=d.finish_wall;focus_last_wall=d.last_wall;focus_hist_n=(int)d.hist_count;
    for(int i=0;i<focus_hist_n;i++)focus_hist[i]=d.hist[i];
   }
  }
 }
 focus_loaded=1;focus_last_save_wall=note_now();
 if(focus_state==RUNNING){
  int64_t now_wall=(int64_t)note_now();
  int64_t end=now_wall<focus_finish_wall?now_wall:focus_finish_wall;
  if(end>focus_last_wall){focus_credit(focus_last_wall,end);focus_last_wall=end;}
  if(now_wall>=focus_finish_wall){
   focus_hist_add(focus_day_of(focus_finish_wall),0,1);
   focus_state=FINISHED;remaining_ms=0;finish_ms=focus_now;focus_display=0;
   focus_save();
  }else{
   remaining_ms=(focus_finish_wall-now_wall)*1000;
   finish_ms=focus_now+remaining_ms;
   focus_display=(int)((remaining_ms+59999)/60000);
   focus_save();
  }
 }
 focus_seen_min=focus_today_minutes();focus_seen_sess=focus_today_sessions();
 dirty=1;
}
static void focus_tick(long long ms){
 if(!focus_loaded)focus_boot(ms);
 focus_now=ms;
 if(focus_state==RUNNING){
  remaining_ms=finish_ms-ms;
  if(remaining_ms<=0){
   int64_t target=focus_finish_wall;
   if(target>focus_last_wall)focus_credit(focus_last_wall,target);
   focus_last_wall=target>focus_last_wall?target:focus_last_wall;
   focus_hist_add(focus_day_of(target),0,1);
   focus_state=FINISHED;remaining_ms=0;focus_display=0;
   focus_save();dirty=1;
  }else{
   int64_t now_wall=(int64_t)note_now();
   int64_t target=now_wall<focus_finish_wall?now_wall:focus_finish_wall;
   if(target>focus_last_wall){focus_credit(focus_last_wall,target);focus_last_wall=target;}
   if(now_wall-focus_last_save_wall>=300){focus_save();focus_last_save_wall=now_wall;}
   int minutes=(int)((remaining_ms+59999)/60000);
   if(minutes!=focus_display){focus_display=minutes;dirty=1;}
  }
 }
 int tm=focus_today_minutes(),ts=focus_today_sessions();
 if(tm!=focus_seen_min||ts!=focus_seen_sess){focus_seen_min=tm;focus_seen_sess=ts;dirty=1;}
}
/* Credit elapsed RUNNING time up to the wall clock; PAUSED is already done. */
static void focus_credit_running(void){
 int64_t now_wall=(int64_t)note_now();
 int64_t target=now_wall<focus_finish_wall?now_wall:focus_finish_wall;
 if(target>focus_last_wall){focus_credit(focus_last_wall,target);focus_last_wall=target;}
}
static void focus_pause(void){
 if(focus_state!=RUNNING)return;
 remaining_ms=finish_ms-focus_now;
 if(remaining_ms<=0){focus_tick(focus_now);return;}
 remaining_ms=((remaining_ms+999)/1000)*1000;
 focus_credit_running();
 focus_state=PAUSED;focus_display=(int)((remaining_ms+59999)/60000);
 focus_save();focus_last_save_wall=note_now();dirty=1;
}
static void focus_start(void){
 if(focus_state==PAUSED){if(remaining_ms<=0)remaining_ms=duration_minutes*60000LL;}
 else remaining_ms=duration_minutes*60000LL;
 int64_t now_wall=(int64_t)note_now();
 focus_last_wall=now_wall;
 focus_finish_wall=now_wall+(remaining_ms+999)/1000;
 finish_ms=focus_now+remaining_ms;
 focus_state=RUNNING;focus_display=(int)((remaining_ms+59999)/60000);
 focus_save();focus_last_save_wall=now_wall;dirty=1;
}
static void focus_end_early(void){
 if(focus_state==RUNNING)focus_credit_running();
 focus_state=READY;remaining_ms=duration_minutes*60000LL;focus_display=duration_minutes;
 focus_save();focus_last_save_wall=note_now();dirty=1;
}
static void focus_touch(int x,int y){
 if(y>=715&&y<=875){
  if(x>=310&&x<=690){
   if(focus_state==RUNNING)focus_pause();else focus_start();
  }else if(x>=758&&x<=1138){
   if(focus_state==READY){duration_minutes=25;remaining_ms=25*60000LL;focus_display=25;focus_save();}
   else if(focus_state==PAUSED)focus_end_early();
   else if(focus_state==RUNNING)focus_end_early();
   else {focus_state=READY;remaining_ms=duration_minutes*60000LL;focus_display=duration_minutes;focus_save();}
  }
 }else if(y>=525&&y<=685&&x>=124&&x<1324&&focus_state==READY){
  const int presets[]={15,25,45};
  int choice=(x-124)/240,old=duration_minutes;
  if(choice<3)duration_minutes=presets[choice];
  else if(choice==3&&duration_minutes>1)duration_minutes--;
  else if(choice==4&&duration_minutes<180)duration_minutes++;
  if(duration_minutes!=old){remaining_ms=duration_minutes*60000LL;focus_display=duration_minutes;focus_save();}
 }
 if(focus_state==READY){remaining_ms=duration_minutes*60000LL;}
 focus_display=(int)((remaining_ms+59999)/60000);
}
static void focus_page(void){
 const wchar_t*labels[]={L"准备开始",L"专注中",L"已暂停",L"专注完成"};
 const wchar_t*actions[]={L"开始",L"暂停",L"继续",L"再来一轮"};
 wchar_t b[48];
 text(724,210,58,labels[focus_state]);
 swprintf(b,36,L"%02d",focus_display);
 text(674,385,260,b);text(985,430,58,L"分钟");
 if(focus_state==READY){
  const wchar_t*choices[]={L"15",L"25",L"45",L"- 1",L"+ 1"};
  for(int i=0;i<5;i++){int x=244+i*240;frame(x-103,552,206,105);text(x,604,36,choices[i]);}
 }else if(focus_state==FINISHED)text(724,606,58,L"休息一下");
 else{
  frame(204,582,1040,32);
  int width=(int)(1030*(duration_minutes*60000LL-remaining_ms)/(duration_minutes*60000LL));
  if(width<0)width=0;if(width>1030)width=1030;
  if(width>0)box(209,587,width,22);
 }
 swprintf(b,48,L"今日专注 %d 分钟  完成 %d 次",focus_today_minutes(),focus_today_sessions());
 text(724,688,36,b);
 frame(310,733,380,112);text(500,789,36,actions[focus_state]);
 frame(758,733,380,112);text(948,789,36,focus_state==FINISHED?L"确定":focus_state==READY?L"重置":L"结束");
}
