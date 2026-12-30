/* V31 native work-progress / off-work countdown / important-date screens. */
static int span; /* 0 today, 1 week, 2 month, 3 year */
static const wchar_t*span_name[]={L"当天",L"本周",L"本月",L"本年"};
static const int span_x[]={250,540,830,1120};

static void kd_dur(wchar_t*out,int n,int minutes){
 if(minutes<0)minutes=0;
 int h=minutes/60,m=minutes%60;
 if(h&&m)swprintf(out,(size_t)n,L"%d 小时 %d 分",h,m);
 else if(h)swprintf(out,(size_t)n,L"%d 小时",h);
 else swprintf(out,(size_t)n,L"%d 分钟",m);
}
static void kd_today_texts(const KdPlan*p,const KdToday*t,wchar_t*state,wchar_t*detail){
 wchar_t d[48];state[0]=detail[0]=0;
 if(t->state==KD_OFF){wcscpy(state,L"今日休假");return;}
 if(t->state==KD_BEFORE){
  kd_dur(d,48,t->to_start);swprintf(detail,48,L"距上班 %ls",d);
  wcscpy(state,t->makeup?L"今天补班":L"尚未上班");return;
 }
 if(t->state==KD_AFTER){
  swprintf(detail,48,L"下班时间 %02d:%02d",p->end/60,p->end%60);
  wcscpy(state,t->makeup?L"今天补班":L"今日已下班");return;
 }
 kd_dur(d,48,t->remaining);swprintf(detail,48,L"距下班 %ls",d);
 wcscpy(state,t->makeup?L"今天补班":t->state==KD_LUNCH?L"午休中":L"工作中");
}
static void kd_home_status(long today,int minute){
 KdToday t=kd_today(&plan,today,minute);KdPeriod p=kd_period(&plan,0,today,minute);
 wchar_t b[128],d[48];
 if(t.state==KD_OFF)swprintf(b,128,L"工作进度 0%%  今日休假");
 else if(t.state==KD_BEFORE){kd_dur(d,48,t.to_start);swprintf(b,128,L"工作进度 0%%  距上班 %ls",d);}
 else if(t.state==KD_AFTER)swprintf(b,128,L"工作进度 100%%  今日已下班");
 else{kd_dur(d,48,t.remaining);swprintf(b,128,L"工作进度 %d%%  距下班 %ls",p.pct,d);}
 text(1055,566,36,b);
}
static void kd_event_raster(const KdEvent*e,int x,int y){
 for(int r=0;r<KD31_EVENT_H;r++){
  const unsigned char*p=e->pixels+r*(KD31_EVENT_W/8);
  for(int c=0;c<KD31_EVENT_W;){
   int a=c;while(c<KD31_EVENT_W&&(p[c>>3]&(1<<(c&7))))c++;
   if(c>a)box(x+a,y+r,c-a,1);
   c++;
  }
 }
}
static void progress_page(long today,int minute){
 KdPeriod pp=kd_period(&plan,span,today,minute);
 KdToday t=kd_today(&plan,today,minute);
 wchar_t b[160],d[64],state[32],detail[48];
 text(724,190,46,L"工作进度");
 for(int i=0;i<4;i++){
  text(span_x[i],268,36,span_name[i]);
  if(i==span)frame(span_x[i]-98,232,196,72);
 }
 swprintf(b,160,L"%d%%",pp.pct);text(380,390,86,b);
 kd_today_texts(&plan,&t,state,detail);
 text(1020,370,46,state);if(detail[0])text(1032,438,36,detail);
 frame(120,490,1210,36);
 int fill=(1200*pp.pct)/100;if(fill>0)box(125,496,fill,24);
 kd_dur(d,64,pp.elapsed);swprintf(b,160,L"已工作 %ls",d);text(360,560,36,b);
 kd_dur(d,64,pp.total);swprintf(b,160,L"应工作 %ls",d);text(1050,560,36,b);
 swprintf(b,160,L"班次 %02d:%02d-%02d:%02d  午休 %02d:%02d-%02d:%02d",
  plan.start/60,plan.start%60,plan.end/60,plan.end%60,
  plan.lunch_start/60,plan.lunch_start%60,plan.lunch_end/60,plan.lunch_end%60);
 text(724,614,36,b);
 box(70,640,1308,2);
 text(724,672,46,L"重要日期");
 if(!plan.count){
  text(724,758,36,L"暂无重要日期");
  text(724,812,28,L"可在手机管理页添加");
  return;
 }
 int order[KD31_EVENT_COUNT];kd_event_order(today,order);
 int show=plan.count>3?3:plan.count;
 for(int i=0;i<show;i++){
  const KdEvent*e=&plan.events[order[i]];int top=696+i*62;
  int y,m,dd;kd_civil_from_days(e->day,&y,&m,&dd);
  kd_event_raster(e,80,top);
  swprintf(b,160,L"%04d-%02d-%02d",y,m,dd);text(760,top+20,36,b);
  long days=(long)e->day-today;
  if(days>0)swprintf(b,160,L"还有 %ld 天",days);
  else if(days==0)swprintf(b,160,L"今天");
  else swprintf(b,160,L"已过 %ld 天",-days);
  text(1100,top+20,36,b);
 }
 if(plan.count>3)swprintf(b,160,L"另有 %d 项  手机管理页查看",plan.count-3),text(724,899,28,b);
}
