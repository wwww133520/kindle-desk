/* V35 pure-clock schedule acceptance (unit + paint bounds). No device I/O. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "win.h"
typedef uint32_t U;
typedef struct {uint16_t x,y,w,h;} Rect;
static U win,gc;
#define SEND(a) (void)(a)
static void io(void*p,int n,int out){(void)p;(void)n;(void)out;}
static void cleararea(int x,int y,int w,int h){}
#include "render.h"
#include <fcntl.h>
#include <io.h>
static const wchar_t*link_diagnostic(void){return L"等待手机接入";}
static void link_switch(void){active=!active;strcpy(address,"http://192.168.1.25:8828");strcpy(pin,"582613");}
static long long at(long day,int hh,int mm){return day*86400LL+hh*3600+mm*60-28800;}
static void setnow(long long t){char b[64];snprintf(b,sizeof b,"KD32_NOW=%lld",t);_putenv(b);}
static void check(int cond,const char*what){if(!cond){fprintf(stderr,"FAIL %s\n",what);exit(1);}}
int main(void){
 loadstate();init_items();notes_boot();focus_boot(0);
 kd_plan_defaults(&plan);
 long mon=kd_days_from_civil(2026,12,28);
 check(kd_is_workday(mon)&&!kd_makeup_day(mon),"2026-12-28 is an ordinary workday");
 pure_enabled=0;pure_suppressed=0;
 pure_update(at(mon,18,0));check(!pure_on,"default off");
 printf("PASS pure clock default off\n");
 pure_enabled=1;pure_suppressed=0;
 pure_update(at(mon,7,0));check(pure_on&&pure_off_state==KD_BEFORE,"before work pure");
 pure_update(at(mon,9,0));check(!pure_on,"working normal");
 pure_update(at(mon,12,30));check(!pure_on,"lunch normal");
 pure_update(at(mon,17,30));check(pure_on&&pure_off_state==KD_AFTER,"after work pure");
 printf("PASS workday: before work pure, working/lunch normal, after 17:30 pure\n");
 pure_update(at(mon+1,8,29));check(pure_on&&pure_off_state==KD_BEFORE,"next morning before start pure");
 pure_update(at(mon+1,8,30));check(!pure_on,"next morning automatic desktop");
 pure_update(at(mon+1,17,30));check(pure_on,"next evening pure");
 printf("PASS next day: pure returns to desktop automatically at 08:30, pure after work\n");
 /* Manual return suppresses until the next on-duty period re-arms it. */
 page=4;tap(724,848,0,0,mon+1);check(!pure_on&&pure_suppressed&&page==0,"manual return tap returns to home");
 pure_update(at(mon+1,18,30));check(!pure_on,"manual return holds that evening");
 pure_update(at(mon+2,8,0));check(!pure_on,"manual return holds before next work");
 pure_update(at(mon+2,9,0));check(!pure_on&&!pure_suppressed,"work re-arms");
 pure_update(at(mon+2,18,0));check(pure_on,"next after-work pure again");
 printf("PASS manual return persists through rest of evening; next work period re-arms after work\n");
 /* A manually returned rest day stays desktop through the weekend, re-arms at work. */
 long sat=kd_days_from_civil(2027,1,2);
 pure_suppressed=0;pure_update(at(sat,10,0));check(pure_on&&pure_off_state==KD_OFF,"holiday rest day pure");
 tap(724,848,0,0,sat);check(!pure_on&&pure_suppressed,"rest day manual return");
 pure_update(at(sat+1,10,0));check(!pure_on,"suppressed rest day remains desktop");
 pure_update(at(sat+2,8,29));check(!pure_on,"suppressed before next work");
 pure_update(at(sat+2,9,0));check(!pure_on&&!pure_suppressed,"next workday clears suppression");
 printf("PASS rest day pure; manual return held until next work period\n");
 /* Recorded make-up workday follows working hours, holiday stays pure. */
 pure_suppressed=0;
 long mk=kd_days_from_civil(2026,9,20);
 check(kd_is_workday(mk)&&kd_makeup_day(mk),"2026-09-20 is recorded make-up workday");
 pure_update(at(mk,10,0));check(!pure_on,"make-up workday working normal");
 pure_update(at(mk,18,0));check(pure_on&&pure_off_state==KD_AFTER,"make-up after work pure");
 long hol=kd_days_from_civil(2026,10,1);
 pure_update(at(hol,10,0));check(pure_on&&pure_off_state==KD_OFF,"recorded public holiday pure");
 printf("PASS recorded make-up workday uses working hours; public holiday pure\n");
 /* Off switch and open phone-management view always win. */
 pure_update(at(mon,18,0));check(pure_on,"pure on before disable");
 pure_enabled=0;pure_update(at(mon,18,0));check(!pure_on&&!pure_suppressed,"disabled exits pure");
 pure_enabled=1;manage=1;pure_update(at(hol,10,0));check(!pure_on,"phone management wins");
 manage=0;
 printf("PASS disable exits immediately; management view suppresses pure\n");
 /* Reminder remains available in pure mode, and tapping it opens notes. */
 memset(&notes.note[0],0,sizeof notes.note[0]);strcpy(notes.note[0].title,"x");notes.note[0].remind_at=(int)at(hol,9,0);
 pure_suppressed=0;pure_update(at(hol,10,0));check(pure_on&&note_due_count(at(hol,10,0))==1,"due reminder in pure");
 setnow(at(hol,10,0));
 page=0;tap(742,704,0,0,hol);check(!pure_on&&pure_suppressed&&page==3,"reminder tap opens notes");
 printf("PASS due note reminder shown/counted in pure; tapping it opens the notes page\n");
 /* Movement and focus-finish alerts stay reachable from the pure clock. */
 pure_suppressed=0;pure_enabled=1;manage=0;move_alert=0;focus_state=FINISHED;
 pure_update(at(mon,18,0));check(pure_on,"pure with finished focus");
 tap(724,760,0,0,mon);check(!pure_on&&pure_suppressed&&page==6,"focus alert opens focus page");
 focus_state=READY;pure_suppressed=0;move_alert=1;
 pure_update(at(mon,18,0));check(pure_on,"pure with movement alert");
 tap(724,760,0,0,mon);check(!pure_on&&pure_suppressed&&page==7,"movement alert opens wellness page");
 move_alert=0;pure_suppressed=0;
 printf("PASS pure clock keeps movement and focus-complete alerts reachable\n");
 /* Drawing both the reminder and normal pure states stays inside the canvas. */
 pure_suppressed=0;pure_enabled=1;manage=0;page=5;
 paint((time_t)at(hol,10,0),1,1,1);check(pure_on,"paint pure with reminder");
 paint((time_t)at(mon,18,0),1,1,1);check(pure_on,"paint pure after work");
 printf("PASS pure clock paints after-work, rest-day and reminder states without bounds violations\n");
 printf("PURE35 TEST PASS\n");
 return 0;
}
