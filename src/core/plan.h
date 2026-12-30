/*
 * Kindle Desk V31/V32 plan state: working hours, recorded China holiday/makeup
 * days (calendar.h), work-progress arithmetic and custom important dates.
 *
 * All data stays on the Kindle in one atomically replaced file, desk31.dat.
 * V30's prefs/note files are never rewritten by these helpers.
 */
#define KD31_PLAN_FILE "desk31.dat"
#define KD31_EVENT_COUNT 6
#define KD31_EVENT_W 480
#define KD31_EVENT_H 40
#define KD31_EVENT_BYTES (KD31_EVENT_W / 8 * KD31_EVENT_H)
#define KD31_TITLE_MAX 64

typedef struct {
 int day;                         /* days since 1970-01-01, Beijing civil date */
 char title[KD31_TITLE_MAX + 1];  /* UTF-8, 1..64 bytes, no control characters */
 unsigned char pixels[KD31_EVENT_BYTES]; /* 480 x 40, 1 bpp, row-major */
} KdEvent;

typedef struct {
 int count, start, end, lunch_start, lunch_end; /* minutes after midnight */
 KdEvent events[KD31_EVENT_COUNT];
} KdPlan;

typedef struct {
 char magic[8];
 uint32_t version, count, start, end, lunch_start, lunch_end;
 KdEvent events[KD31_EVENT_COUNT];
 uint32_t checksum;
} KdPlanDisk;

static KdPlan plan = {
 .count=0, .start=8*60+30, .end=17*60+30,
 .lunch_start=12*60, .lunch_end=13*60+30
};

static void kd_plan_defaults(KdPlan*p){
 memset(p,0,sizeof *p);
 p->start=8*60+30; p->end=17*60+30;
 p->lunch_start=12*60; p->lunch_end=13*60+30;
}

/* ---- civil-date helpers (independent of the host's local timezone) ---- */
static int kd_leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int kd_month_days(int y,int m){
 static const int dm[]={31,28,31,30,31,30,31,31,30,31,30,31};
 return m==2&&kd_leap(y)?29:m>=1&&m<=12?dm[m-1]:0;
}
static int kd_valid_ymd(int y,int m,int d){
 return y>=2020&&y<=2099&&m>=1&&m<=12&&d>=1&&d<=kd_month_days(y,m);
}
/* Howard Hinnant's civil calendar algorithms, epoch 1970-01-01 = day 0. */
static long kd_days_from_civil(int y,int m,int d){
 y-=m<=2;
 long era=(y>=0?y:y-399)/400;
 unsigned yoe=(unsigned)(y-era*400);
 unsigned doy=(unsigned)((153*(m+(m>2?-3:9))+2)/5+d-1);
 unsigned doe=yoe*365+yoe/4-yoe/100+doy;
 return era*146097+(long)doe-719468;
}
static void kd_civil_from_days(long z,int*yy,int*mm,int*dd){
 z+=719468;
 long era=(z>=0?z:z-146096)/146097;
 unsigned doe=(unsigned)(z-era*146097);
 unsigned yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
 int y=(int)yoe+(int)era*400;
 unsigned doy=doe-(365*yoe+yoe/4-yoe/100);
 unsigned mp=(5*doy+2)/153;
 unsigned d=doy-(153*mp+2)/5+1;
 int m=(int)mp+(mp<10?3:-9);
 y+=m<=2;
 if(yy)*yy=y;if(mm)*mm=m;if(dd)*dd=(int)d;
}
static int kd_parse_date(const char*s,int len){
 if(len!=10||s[4]!='-'||s[7]!='-')return -1;
 for(int i=0;i<10;i++)if(i!=4&&i!=7&&(s[i]<'0'||s[i]>'9'))return -1;
 int y=(s[0]-'0')*1000+(s[1]-'0')*100+(s[2]-'0')*10+s[3]-'0';
 int m=(s[5]-'0')*10+s[6]-'0';
 int d=(s[8]-'0')*10+s[9]-'0';
 if(!kd_valid_ymd(y,m,d))return -1;
 return (int)kd_days_from_civil(y,m,d);
}
static void kd_format_date(int day,char*out,int n){
 int y,m,d;kd_civil_from_days(day,&y,&m,&d);
 snprintf(out,n,"%04d-%02d-%02d",y,m,d);
}
static int kd_valid_title(const char*s,int bytes){
 if(bytes<1||bytes>KD31_TITLE_MAX)return 0;
 for(int i=0;i<bytes;i++)if((unsigned char)s[i]<32||(unsigned char)s[i]==127)return 0;
 return 1;
}

/* ---- schedule and recorded official calendar (holiday() from calendar.h) ---- */
static int kd_valid_schedule(const KdPlan*p){
 int s=p->start,e=p->end,ls=p->lunch_start,le=p->lunch_end;
 if(s<0||s>=1440||e<0||e>=1440||ls<0||ls>=1440||le<0||le>=1440)return 0;
 if(s>=e||ls>le||ls<s||le>e)return 0;
 return (e-s)>(le-ls); /* the working part of a day must be positive */
}
static int kd_is_workday(long day){
 int h=holiday(day);
 if(h<0)return 1;             /* recorded make-up workday */
 if(h>0)return 0;             /* recorded public holiday */
 int w=dt(day).tm_wday;       /* Sunday=0; unrecorded years fall back to Mon-Fri */
 return w>=1&&w<=5;
}
static int kd_makeup_day(long day){return holiday(day)<0;}
static int kd_daily_minutes(const KdPlan*p){
 return p->end-p->start-(p->lunch_end-p->lunch_start);
}
static int kd_scheduled_minutes(const KdPlan*p,long day){
 return kd_is_workday(day)?kd_daily_minutes(p):0;
}
static int kd_worked_minutes(const KdPlan*p,long day,int minute){
 if(!kd_is_workday(day)||minute<=p->start)return 0;
 if(minute>p->end)minute=p->end;
 int w=minute-p->start;
 if(p->lunch_end>p->lunch_start&&minute>p->lunch_start){
  int stop=minute<p->lunch_end?minute:p->lunch_end;
  if(stop>p->lunch_start)w-=stop-p->lunch_start;
 }
 return w>0?w:0;
}

enum { KD_OFF=0, KD_BEFORE, KD_WORKING, KD_LUNCH, KD_AFTER };
typedef struct {
 int state, scheduled, elapsed, remaining, to_start, makeup;
} KdToday;

static KdToday kd_today(const KdPlan*p,long day,int minute){
 KdToday r;memset(&r,0,sizeof r);
 r.scheduled=kd_scheduled_minutes(p,day);
 r.makeup=kd_makeup_day(day);
 if(!r.scheduled){r.state=KD_OFF;return r;}
 if(minute<p->start){r.state=KD_BEFORE;r.to_start=p->start-minute;r.remaining=r.scheduled;return r;}
 r.elapsed=kd_worked_minutes(p,day,minute);
 r.remaining=r.scheduled-r.elapsed;
 if(minute>=p->end)r.state=KD_AFTER;
 else if(p->lunch_end>p->lunch_start&&minute>=p->lunch_start&&minute<p->lunch_end)r.state=KD_LUNCH;
 else r.state=KD_WORKING;
 return r;
}

/* span: 0 today, 1 Monday-Sunday week, 2 calendar month, 3 calendar year. */
typedef struct {int elapsed,total,pct;long first,last;} KdPeriod;
static KdPeriod kd_period(const KdPlan*p,int span,long today,int minute){
 KdPeriod r;memset(&r,0,sizeof r);
 struct tm d=dt(today);
 if(span==0){r.first=r.last=today;}
 else if(span==1){
  int back=(d.tm_wday+6)%7;
  r.first=today-back;r.last=r.first+6;
 }else if(span==2){
  int y=d.tm_year+1900,m=d.tm_mon+1;
  r.first=kd_days_from_civil(y,m,1);
  int ny=y,nm=m+1;if(nm>12){nm=1;ny++;}
  r.last=kd_days_from_civil(ny,nm,1)-1;
 }else{
  int y=d.tm_year+1900;
  r.first=kd_days_from_civil(y,1,1);
  r.last=kd_days_from_civil(y+1,1,1)-1;
 }
 for(long k=r.first;k<=r.last;k++){
  int s=kd_scheduled_minutes(p,k);
  r.total+=s;
  if(k<today)r.elapsed+=s;
  else if(k==today)r.elapsed+=kd_worked_minutes(p,k,minute);
 }
 if(r.elapsed<0)r.elapsed=0;
 if(r.elapsed>r.total)r.elapsed=r.total;
 if(r.total>0)r.pct=(r.elapsed*100+r.total/2)/r.total;
 if(r.pct>100)r.pct=100;
 return r;
}
/* Upcoming dates first by proximity, then past dates by recency. */
static void kd_event_order(long today,int*out){
 int n=plan.count;
 for(int i=0;i<n;i++)out[i]=i;
 for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){
  const KdEvent*a=&plan.events[out[i]],*b=&plan.events[out[j]];
  int au=a->day>=today,bu=b->day>=today;
  int swap=0;
  if(au!=bu)swap=bu;
  else if(au)swap=a->day>b->day;
  else swap=a->day<b->day;
  if(swap){int t=out[i];out[i]=out[j];out[j]=t;}
 }
}

/* ---- atomic local persistence with magic/version/checksum ---- */
static uint32_t kd_fnv(const void*v,size_t n){
 const unsigned char*s=v;uint32_t h=2166136261u;
 while(n--){h^=*s++;h*=16777619u;}
 return h;
}
static void kd_boot(void){
 kd_plan_defaults(&plan);
 FILE*f=fopen(KD31_PLAN_FILE,"rb");if(!f)return;
 KdPlanDisk d;int ok=fread(&d,sizeof d,1,f)==1;fclose(f);
 if(!ok||memcmp(d.magic,"KD31PLAN",8)||d.version!=1||d.count>(uint32_t)KD31_EVENT_COUNT)return;
 if(d.checksum!=kd_fnv(&d,sizeof(d)-sizeof(d.checksum)))return;
 KdPlan p;memset(&p,0,sizeof p);p.count=(int)d.count;p.start=(int)d.start;p.end=(int)d.end;
 p.lunch_start=(int)d.lunch_start;p.lunch_end=(int)d.lunch_end;
 if(!kd_valid_schedule(&p))return;
 int lo=(int)kd_days_from_civil(2020,1,1),hi=(int)kd_days_from_civil(2099,12,31);
 for(int i=0;i<p.count;i++){
  if(d.events[i].day<lo||d.events[i].day>hi)return;
  char*end=memchr(d.events[i].title,0,KD31_TITLE_MAX+1);
  if(!end||!kd_valid_title(d.events[i].title,(int)(end-d.events[i].title)))return;
  p.events[i]=d.events[i];
 }
 plan=p;
}
static int kd_save_plan(const KdPlan*p){
 KdPlanDisk d;memset(&d,0,sizeof d);memcpy(d.magic,"KD31PLAN",8);
 d.version=1;d.count=(uint32_t)p->count;d.start=(uint32_t)p->start;d.end=(uint32_t)p->end;
 d.lunch_start=(uint32_t)p->lunch_start;d.lunch_end=(uint32_t)p->lunch_end;
 for(int i=0;i<p->count;i++)d.events[i]=p->events[i];
 d.checksum=kd_fnv(&d,sizeof(d)-sizeof(d.checksum));
 FILE*f=fopen("desk31.tmp","wb");if(!f)return 0;
 int ok=fwrite(&d,sizeof d,1,f)==1;
 if(ok&&fflush(f))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(f)))ok=0;
#endif
 if(fclose(f)||!ok){remove("desk31.tmp");return 0;}
 if(rename("desk31.tmp",KD31_PLAN_FILE)){remove("desk31.tmp");return 0;}
 return 1;
}
