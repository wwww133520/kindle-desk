/*
 * V35 optional after-work pure clock.  Off by default (place35.dat).
 * It is shown exactly when pure mode is enabled and the current Beijing civil
 * time is outside the scheduled working periods, honouring the recorded
 * holidays/make-up workdays in calendar.h.  Manual "return to desktop"
 * suppresses it until the next on-duty period re-arms it.  The phone
 * management view always wins while open.  Long-press exit is handled by
 * clock.c's hold logic regardless of what is painted here.
 */
static int pure_on, pure_off_state=KD_OFF;
static long pure_next_day=-1;
static int pure_next_min;

static void pure_update(time_t utc){
 pure_on=0;pure_next_day=-1;pure_next_min=0;pure_off_state=KD_OFF;
 if(!pure_enabled){pure_suppressed=0;return;}
 if(manage)return;
 time_t t=utc+KD_REGION_TZ_OFFSET_SECONDS;struct tm d=*gmtime(&t);long day=(long)(t/86400);
 int minute=d.tm_hour*60+d.tm_min;
 KdToday td=kd_today(&plan,day,minute);
 int working=(td.state==KD_WORKING||td.state==KD_LUNCH);
 if(working){pure_suppressed=0;return;}
 pure_off_state=td.state;
 if(pure_suppressed)return;
 pure_on=1;
 for(long k=day;k<day+400;k++){
  if(!kd_is_workday(k))continue;
  if(k==day&&minute>=plan.start)continue;
  pure_next_day=k;pure_next_min=plan.start;break;
 }
}
static void pure_page(struct tm*d,time_t utc){
 wchar_t b[128];
 swprintf(b,128,L"%02d:%02d",d->tm_hour,d->tm_min);
 text(724,318,318,b);
 swprintf(b,128,L"%d年%02d月%02d日  星期%lc",d->tm_year+1900,d->tm_mon+1,d->tm_mday,L"日一二三四五六"[d->tm_wday]);
 text(724,496,46,b);
 const wchar_t*status=pure_off_state==KD_OFF?L"今日休假":pure_off_state==KD_BEFORE?L"尚未上班":L"今日已下班";
 text(724,566,46,status);
 if(pure_next_day>=0){
  int y,m,dd;kd_civil_from_days(pure_next_day,&y,&m,&dd);
   long today=(long)((utc+KD_REGION_TZ_OFFSET_SECONDS)/86400);
  if(pure_next_day==today)swprintf(b,128,L"下次上班  今天 %02d:%02d",pure_next_min/60,pure_next_min%60);
  else if(pure_next_day==today+1)swprintf(b,128,L"下次上班  明天 %02d:%02d",pure_next_min/60,pure_next_min%60);
  else swprintf(b,128,L"下次上班  %d月%d日 %02d:%02d",m,dd,pure_next_min/60,pure_next_min%60);
  text(724,634,36,b);
 }
 int due=note_due_count(utc);
 if(due>0){
 swprintf(b,128,L"便签提醒 %d 项  轻触查看",due);
  text(724,704,36,b);
  frame(344,676,760,56);
 }
 if(move_alert)text(724,760,36,L"请起身活动");
 else if(focus_state==FINISHED)text(724,760,36,L"专注完成");
 frame(464,800,520,96);
 text(724,848,36,L"返回桌面");
}
