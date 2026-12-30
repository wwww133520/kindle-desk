#include <math.h>
#include <wchar.h>
#include <sys/stat.h>
#include "glyph.h"
#include "region.h"
static U backing;
static Rect batch[500];static int count;
// Theme 0 is the original black-on-white look; theme 1 is white-on-black.
// Two GCs let the flip clock use the opposite ink without changing theme.
static U gc_black=1,gc_white=0,pix_black=0,pix_white=0;
static int theme=0;
static int page,style,done,rate=1,request,dirty=1;
static long selected;
static const int rates[]={15,30,60};
#include "place.h"
static void flush(void){
 if(!count)return;
 U hdr[]={70|((3+2*count)<<16),backing?backing:win,gc};SEND(hdr);io(batch,count*8,1);count=0;
}
#include "delta.h"
static int y_offset;
static void box(int x,int y,int w,int h){
 if(collect){
  y+=y_offset;
  if(x<0||y<0||w<0||h<0||x+w>1448||y+h>1072){
#ifdef _WIN32
   abort();
#endif
   return;
  }
  for(int j=0;j<h;j++)memset(frames[front^1][y+j]+x,gc==gc_black,w);
  return;
 }
 batch[count++]=(Rect){1072-y-h-y_offset,x,h,w};if(count==500)flush();
}
static void theme_apply(void){
 flush();
 gc=theme?gc_white:gc_black;
 U a[]={2|(4<<16),win,2,(U)(theme?pix_black:pix_white)};
 SEND(a);
}
static void text(int x,int y,int size,const wchar_t*s){
 const Glyph *a[96];int n=0,w=0;
 while(*s&&n<96){
 for(unsigned i=0;i<sizeof glyphs/sizeof *glyphs;i++)if(glyphs[i].size==size&&glyphs[i].code==(int)*s){
 a[n++]=glyphs+i;w+=glyphs[i].width;break;}
 s++;
 }
 x-=w/2;
 for(int i=0;i<n;i++){
 const Glyph*g=a[i];for(int j=0;j<g->n;j++){
 Rect r=ink[g->offset+j];box(x+(int16_t)r.x,y+(int16_t)r.y,r.w,1);
 }x+=g->width;
 }
}
static void datepart(struct tm*d,long days,int cal){
 wchar_t b[96];
 swprintf(b,96,L"%d月%d日  星期%lc",d->tm_mon+1,d->tm_mday,L"日一二三四五六"[d->tm_wday]);
 if(!cal)text(467,666,58,b);
 long idx=days-20089;
 if(idx>=0&&idx<(long)(sizeof lunar/sizeof *lunar)){
 int v=lunar[idx],m=v/32,a=v%32;
 const wchar_t*months[]={L"",L"正",L"二",L"三",L"四",L"五",L"六",L"七",L"八",L"九",L"十",L"冬",L"腊"};
 swprintf(b,96,L"农历 %ls%ls月%lc%lc",m>16?L"闰":L"",months[m%16],a<=10?L'初':a<=19?L'十':a==20?L'二':a<30?L'廿':L'三',L"十一二三四五六七八九"[a%10]);
 text(cal?724:467,cal?850:792,46,b);}
}
static int number(char*p,char*k,int*value,int min,int max){
 char*q=strstr(p,k);if(!q)return 0;q+=strlen(k);
 char*e;double v=strtod(q,&e);if(e==q||!isfinite(v)||v<min||v>max||!strchr(",]}",*e))return 0;
 *value=(int)round(v);return 1;
}
typedef struct{int temp,code,lo,hi,wind,dir;} Weather;
static int readwx(const char*file,Weather*w){
 char s[16384];FILE*f=fopen(file,"rb");if(!f)return 0;
 int n=fread(s,1,sizeof s-1,f);fclose(f);s[n]=0;
 char*p=strstr(s,"\"current\":{"),*d=strstr(s,"\"daily\":{");
 return p&&d&&number(p,"\"temperature_2m\":",&w->temp,-80,65)&&number(p,"\"weather_code\":",&w->code,0,99)&&number(p,"\"wind_speed_10m\":",&w->wind,0,500)&&number(p,"\"wind_direction_10m\":",&w->dir,0,360)&&number(d,"\"temperature_2m_min\":[",&w->lo,-80,65)&&number(d,"\"temperature_2m_max\":[",&w->hi,-80,65)&&w->lo<=w->hi;
}
static const wchar_t*sky(int c){
 return c==0?L"晴":c==1?L"少云":c==2?L"多云":c==3?L"阴":c<=48?L"雾":c<=55?L"毛毛雨":c<=57?L"冻雨":c==61?L"小雨":c==63?L"中雨":c==65?L"大雨":c<=67?L"冻雨":c<=77?L"雪":c<=82?L"阵雨":c<=86?L"阵雪":L"雷阵雨";
}
static void weather(int offline){
 Weather w;struct stat st;wchar_t b[96];
 char cache[40];weather_cache_path(city_id,cache,sizeof cache);
 text(1185,190,46,city_name(city_id));
 if(!readwx(cache,&w)||stat(cache,&st)){
 text(1185,350,46,L"天气");text(1185,430,28,offline?L"等待联网":L"等待数据");return;}
 swprintf(b,96,L"%d°C",w.temp);text(1185,282,86,b);text(1185,365,46,sky(w.code));
 swprintf(b,96,L"%d ~ %d°C",w.lo,w.hi);text(1185,425,36,b);
 int scale[]={1,6,12,20,29,39,50,62,75,89,103,118,134,150,167,184,202},level=0;
 while(level<17&&w.wind>=scale[level])level++;
 const wchar_t*dir[]={L"北",L"东北",L"东",L"东南",L"南",L"西南",L"西",L"西北"};
 swprintf(b,96,L"%ls风 %d级",dir[((w.dir+22)/45)%8],level);text(1185,480,36,b);
 time_t t=st.st_mtime+KD_REGION_TZ_OFFSET_SECONDS;struct tm a=*gmtime(&t);
 /* CC BY 4.0 attribution for Open-Meteo data, shown next to the location.
    On the home card the weather block ends at y=546, so the attribution takes
    the last line; the full weather page keeps both timestamp and attribution. */
 if(page==1){
  swprintf(b,96,L"%ls %02d/%02d %02d:%02d",offline?L"离线":L"更新",a.tm_mon+1,a.tm_mday,a.tm_hour,a.tm_min);text(1185,530,28,b);
  text(1185,570,28,L"天气数据 Open-Meteo.com");
 }else text(1185,530,28,L"天气数据 Open-Meteo.com");
}
#include "migrate.h"
static void kd_boot(void);
static void v35_load(void);
/* Every user-visible save goes through these helpers.  prefs is replaced by
   an fsynced temporary file; a failed write never publishes new state. */
static int store_prefs(int s,int d,int r,int t){
 FILE*f=fopen("prefs.tmp","w");if(!f)return 0;
 int ok=fprintf(f,"%d %d %d %d\n",s,d,r,t)>0;
 if(ok&&fflush(f))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(f)))ok=0;
#endif
 if(fclose(f)||!ok){remove("prefs.tmp");return 0;}
 if(rename("prefs.tmp","prefs")){remove("prefs.tmp");return 0;}
 return 1;
}
/* Journal of the old three prefs fields + the item index.  An edit writes a
   complete note.tmp first, then this journal, then prefs, then renames the
   note.  Startup rolls back the old prefs if note.tmp still exists; if the
   rename already happened, the transaction is committed and only the
   journal is removed. */
static int store_txn(int s,int d,int r,int t,int i){
 FILE*f=fopen("txn.tmp","w");if(!f)return 0;
 int ok=fprintf(f,"2 %d %d %d %d %d\n",s,d,r,t,i)>0;
 if(ok&&fflush(f))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(f)))ok=0;
#endif
 if(fclose(f)||!ok){remove("txn.tmp");return 0;}
 if(rename("txn.tmp","txn")){remove("txn.tmp");return 0;}
 return 1;
}
static void recover_store(void){
 FILE*f=fopen("txn","r");
 int v=-1,s=0,d=0,r=0,t=0,i=-1;
 int valid=0;
 if(f&&fscanf(f,"%d",&v)==1){
  if(v==2)valid=fscanf(f,"%d %d %d %d %d",&s,&d,&r,&t,&i)==5;
  else if(v==1)valid=fscanf(f,"%d %d %d %d",&s,&d,&r,&i)==4;
 }
 valid=valid&&s>=0&&s<3&&d>=0&&d<32&&r>=0&&r<3&&t>=0&&t<2&&i>=0&&i<5;
 if(f)fclose(f);
 if(valid){
   FILE*nf=fopen("note.tmp","rb");
   if(nf){
    fclose(nf);
    if(store_prefs(s,d,r,t)){remove("note.tmp");remove("txn");}
  }else remove("txn");
 }else{
  remove("txn");remove("txn.tmp");remove("note.tmp");
 }
 remove("prefs.tmp");
}
static void loadstate(void){
 kd_migrate_v36();
 recover_store();
 FILE*f=fopen("prefs","r");int a,b,c,t=0,n=0;
 if(f){n=fscanf(f,"%d%d%d%d",&a,&b,&c,&t);if(n>=3&&a>=0&&a<3&&b>=0&&b<32&&c>=0&&c<3){style=a;done=b;rate=c;theme=(n==4&&t==1)?1:0;}fclose(f);}
 kd_boot();
 v35_load();
}
static int save(void){return store_prefs(style,done,rate,theme);}
static struct tm dt(long day){time_t t=day*86400LL;return *gmtime(&t);}
static int first(long day){return day-dt(day).tm_mday+1;}
static int start(long d){int f=first(d);return f-(dt(f).tm_wday+6)%7;}
static void frame(int x,int y,int w,int h){
 box(x,y,w,3);box(x,y+h-3,w,3);box(x,y,3,h);box(x+w-3,y,3,h);
}
static void num(int x,int y,int n){wchar_t b[16];swprintf(b,16,L"%d",n);text(x,y,36,b);}
#include "calendar.h"
#include "plan.h"
static void hand(double v,int len,int width,int begin){
 double a=v*6.28318530718;
 for(int i=begin;i<=len;i++)box(467+(int)(sin(a)*i)-width/2,335-(int)(cos(a)*i)-width/2,width,width);
}
#include "flip.h"
#include "qr.h"
static void face(struct tm d){
 wchar_t b[16];
 if(style==2){
 for(int i=0;i<60;i++)hand(i/60.,190,i%5?4:9,i%5?181:166);
 hand(d.tm_hour/12.+d.tm_min/720.,110,16,-12);hand(d.tm_min/60.,157,9,-12);
 }else if(style==1){
 flip_card(265,d.tm_hour,145);flip_card(669,d.tm_min,145);
 }else{
 swprintf(b,16,L"%02d:%02d",d.tm_hour,d.tm_min);text(467,318,318,b);}
}
#include "items.h"
#include "progress.h"
static void home_date_lunar(struct tm*d,long today){
 wchar_t b[128],date[64],lun[64];
 swprintf(date,64,L"%d月%d日  星期%lc",d->tm_mon+1,d->tm_mday,L"日一二三四五六"[d->tm_wday]);
 wcscpy(b,date);
 long idx=today-20089;
 if(idx>=0&&idx<(long)(sizeof lunar/sizeof *lunar)){
  int v=lunar[idx],m=v/32,a=v%32;
  const wchar_t*months[]={L"",L"正",L"二",L"三",L"四",L"五",L"六",L"七",L"八",L"九",L"十",L"冬",L"腊"};
  swprintf(lun,64,L"农历 %ls%ls月%lc%lc",m>16?L"闰":L"",months[m%16],a<=10?L'初':a<=19?L'十':a==20?L'二':a<30?L'廿':L'三',L"十一二三四五六七八九"[a%10]);
  swprintf(b,128,L"%ls  %ls",date,lun);
 }
 text(300,566,36,b);
}
static void home_notes(time_t now){
 int order[KD32_MAX_NOTES],n=note_order(now,order),total=note_count(),dn=note_done_count(),due=note_due_count(now);
 wchar_t b[96];
 box(60,596,1328,2);
 text(150,628,46,L"便签");
 swprintf(b,96,L"待办 %d / 共 %d",total-dn,total);text(1080,628,36,b);
 if(due>0){swprintf(b,96,L"提醒 %d",due);text(1315,628,36,b);}
 if(!n){text(724,780,36,L"暂无待办便签");return;}
 int shown=n<KD32_HOME_ROWS?n:KD32_HOME_ROWS;
 for(int r=0;r<shown;r++){
  int i=order[r],top=KD32_HOME_ROW_Y+r*KD32_HOME_ROW_H;KdNote*nt=&notes.note[i];
  const wchar_t*tag=NULL;
  if(!nt->done){
   if(note_is_due(nt,now))tag=L"提醒";
   else if(nt->pinned)tag=L"置顶";
   else if(nt->remind_at>0)tag=L"稍后";
  }
  if(tag)text(34,top+28,28,tag);
  if(nt->bitmap_valid)raster_pixels(nt->pixels,70,top);
  else text(550,top+28,36,note_defaults[i<5?i:0]);
  if(nt->done)text(1220,top+28,36,L"已完成");
  else{
   frame(KD32_HOME_COMPLETE_X,top+2,KD32_HOME_BUTTON_W,KD32_HOME_BUTTON_H);
   text(KD32_HOME_COMPLETE_X+KD32_HOME_BUTTON_W/2,top+28,36,L"完成");
   frame(KD32_HOME_SNOOZE_X,top+2,KD32_HOME_BUTTON_W,KD32_HOME_BUTTON_H);
   text(KD32_HOME_SNOOZE_X+KD32_HOME_BUTTON_W/2,top+28,36,L"稍后");
  }
  box(64,top+61,1320,1);
 }
}
static void settings(void){
 const wchar_t*labels[]={L"极简数字",L"翻页",L"指针"};
 text(300,190,36,L"下班纯钟");
 frame(700,152,340,76);text(870,190,36,pure_enabled?L"开启":L"关闭");
 text(220,305,36,L"钟面");text(220,548,36,L"刷新间隔");text(220,700,36,L"主题");
 for(int i=0;i<3;i++){
 int x=505+305*i;wchar_t b[32];text(x,305,36,labels[i]);
 swprintf(b,32,L"%d 分钟",rates[i]);text(x,548,36,b);
 if(i==style)frame(x-130,247,260,116);
 if(i==rate)frame(x-130,490,260,116);}
 for(int i=0;i<2;i++){
 int x=505+305*i;text(x,700,36,i==0?L"白底":L"黑底");
 if(i==theme)frame(x-130,647,260,116);}
 frame(484,788,480,98);text(724,837,36,L"首页布局");
}
static int series(char*s,char*k,int*a){
 char*p=strstr(s,k);if(!p)return 0;p+=strlen(k);
 for(int i=0;i<7;i++){char*e;double v=strtod(p,&e);if(e==p||!isfinite(v)||v<-90||v>110||*e!=(i==6?']':','))return 0;a[i]=round(v);p=e+1;}return 1;
}
#include "hours.h"
#include "symbols.h"
static void forecast(int offline,struct tm*dtime){
 weather(offline);box(928,177,2,695);text(190,203,36,L"七日预报");text(460,203,36,L"逐小时");text(765,203,36,L"刷新");box(hourly?395:110,241,hourly?130:160,5);
 char cache[40];weather_cache_path(city_id,cache,sizeof cache);
 FILE*f=fopen(cache,"r");if(!f)return;
 char s[16384];s[fread(s,1,sizeof s-1,f)]=0;fclose(f);
 char*p=strstr(s,"\"daily\":{");int lo[7],hi[7],code[7];if(hourly){if(!hours(s,dtime,1))text(470,515,36,L"等待联网  请刷新");return;}
 if(!p||!series(p,"\"temperature_2m_min\":[",lo)||!series(p,"\"temperature_2m_max\":[",hi)||!series(p,"\"weather_code\":[",code)){text(470,515,36,L"等待联网");return;}
 char*q=strstr(p,"\"time\":[");if(!q)return;q+=8;
 for(int i=0;i<7;i++){
 int m,d;if(sscanf(q,"\"%*d-%d-%d\"",&m,&d)!=2)return;
 wchar_t b[40];int y=310+85*i;
 swprintf(b,40,L"%02d/%02d",m,d);text(166,y,36,b);symbol(312,y,code[i]);text(454,y,46,sky(code[i]));
 swprintf(b,40,L"%d ~ %d°C",lo[i],hi[i]);text(730,y,36,b);
 q=strchr(q,',');if(!q)break;q++;}
}
#include "focus.h"
#include "wellness.h"
#include "status_view.h"
#include "pure.h"
static void paint(time_t utc,int full,int wx,int offline){
 time_t t=utc+KD_REGION_TZ_OFFSET_SECONDS;struct tm d=*gmtime(&t);wchar_t b[72];
 if(!selected)selected=t/86400;
 (void)wx;dirty=0;
 gc=theme?gc_white:gc_black;collect=1;
 memset(frames[front^1],theme,sizeof frames[0]);
 pure_update(utc);
 const wchar_t*nav[]={L"首页",L"天气",L"日历",L"待办",L"进度",L"设置",L"专注",L"健康"};
 swprintf(b,72,L"%d年%02d月%02d日  /  %ls",d.tm_year+1900,d.tm_mon+1,d.tm_mday,city_name(city_id));text(270,71,28,b);
 if(!pure_on){
  if(move_alert&&page!=7&&focus_state!=FINISHED)text(724,71,36,L"请起身活动");else if(focus_state!=READY&&page!=6){swprintf(b,72,L"专注 %d 分钟",focus_display);text(724,71,36,focus_state==FINISHED?L"专注完成":focus_state==PAUSED?L"已暂停":b);}else if(page){swprintf(b,72,L"%02d:%02d",d.tm_hour,d.tm_min);text(724,71,36,b);}
  else countdown(t/86400);
 }
 header_controls();box(60,130,1328,3);box(60,925,1328,3);
 if(pure_on){pure_page(&d,utc);present(full);return;}
 for(int i=0;i<8;i++){int x=(i*2+1)*1448/16;text(x,996,36,nav[i]);if(i==page)box(x-65,1040,130,7);}
 switch(page){
 case 0:home_draw(d,t,utc,offline);break;
 case 1:forecast(offline,&d);break;
 case 2:calendar(t/86400);break;
 case 3:tasks();break;
 case 4:progress_page(t/86400,d.tm_hour*60+d.tm_min);break;
 case 5:settings();break;case 6:focus_page();break;case 7:wellness_page();break;case 8:layout_page();break;}
 present(full);
}
static void tap(int x,int y,int dx,int dy,long today){
 dirty=1;
 if(manage){if(y>=925){manage=0;}else{if(y>700){if(active)link_switch();manage=0;}return;}} if(abs(dx)>160&&abs(dx)>abs(dy)*2){page=(page+(dx<0?1:7))%8;if(page==2)selected=today;return;}
 if(pure_on){
  if(y>=790&&y<=905&&x>=450&&x<=998){pure_suppressed=1;pure_on=0;page=0;return;}
  if(y>735&&y<790&&x>=330&&x<=1110){
   if(move_alert){pure_suppressed=1;pure_on=0;page=7;return;}
   if(focus_state==FINISHED){pure_suppressed=1;pure_on=0;page=6;return;}
  }
  if(y>=670&&y<=735&&x>=330&&x<=1110&&note_due_count(note_now())>0){pure_suppressed=1;pure_on=0;page=3;return;}
  return;
 }
 if(abs(dx)>60||abs(dy)>60)return;
 if(y>=925){page=x*8/1448;if(page==2)selected=today;return;}
 if(y<135){if(x>480&&x<970&&move_alert&&focus_state!=FINISHED)page=7;else if(x>480&&x<970&&focus_state!=READY)page=6;else if(x<1000)page=0;return;}if(page==7){wellness_tap(x,y);return;}if(page==8){layout_tap(x,y);return;}if(page==5&&y>=775){page=8;return;}if(page==6){focus_touch(x,y);return;}
   if(!page){
    y=home_y(y);if(y<0)return;if(y<546){if(x>=928)page=1;else{int old=style;style=(style+1)%3;if(!save())style=old;}return;}
    if(y<596){if(x<650){page=2;selected=today;}else page=4;return;}
    if(y<646){page=3;return;}
    if(y>=KD32_HOME_ROW_Y&&y<KD32_HOME_ROW_Y+KD32_HOME_ROWS*KD32_HOME_ROW_H){
     time_t now=note_now();int o[KD32_MAX_NOTES],n=note_order(now,o),row=(y-KD32_HOME_ROW_Y)/KD32_HOME_ROW_H,top=KD32_HOME_ROW_Y+row*KD32_HOME_ROW_H;
     if(row<n&&y>=top+2&&y<top+2+KD32_HOME_BUTTON_H){
      int i=o[row];
      if(!notes.note[i].done&&x>=KD32_HOME_COMPLETE_X&&x<KD32_HOME_COMPLETE_X+KD32_HOME_BUTTON_W){note_device_complete(i,now);return;}
      if(!notes.note[i].done&&x>=KD32_HOME_SNOOZE_X&&x<KD32_HOME_SNOOZE_X+KD32_HOME_BUTTON_W){note_device_snooze(i,now);return;}
     }
    }
    page=3;return;
   }
 else if(page==1&&x<910&&y<265){if(x>610)request=1;else hourly=x>=325;}
 else if(page==2){
 long a=selected;
 if(y<250){if(x<360)a=first(first(a)-1);else if(x>1130)a=first(first(a)+32);else if(x>870)a=today;}
 else if(y>=326&&y<800&&x>=59&&x<1389){long b=start(a)+(y-326)/79*7+(x-59)/190;if(first(b)==first(a))a=b;}
 if(a>=20089&&a<20089+(long)(sizeof lunar/sizeof *lunar))selected=a;
    }else if(page==3&&x>=910&&y<270){link_switch();manage=active||!address[0];}else if(page==3&&y>=282&&y<867){int o[KD32_MAX_NOTES],n=note_order(note_now(),o),row=(y-282)/117;if(row<n)note_device_toggle(o[row],note_now());}
    else if(page==4&&y>=225&&y<310){for(int i=0;i<4;i++)if(x>=span_x[i]-105&&x<span_x[i]+105){span=i;break;}}
     else if(page==5&&y>=145&&y<235&&x>=690&&x<1050){v35_set_pure(pure_enabled?0:1);pure_suppressed=0;}
     else if(page==5&&x>=353&&x<1268){int i=(x-353)/305,oldstyle=style,oldrate=rate,oldtheme=theme,refresh=0;if(abs(y-305)<80)style=i;if(abs(y-548)<80){rate=i;refresh=1;}if(abs(y-700)<80&&i<2)theme=i;if(!save()){style=oldstyle;rate=oldrate;theme=oldtheme;}else{if(refresh)request=1;if(theme!=oldtheme)theme_apply();}}
}
