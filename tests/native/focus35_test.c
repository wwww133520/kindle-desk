/* V35 focus statistics unit acceptance (tests/focus35_test.cjs runs it).
 * Uses the KD32_NOW wall-clock hook so day boundaries and restarts are exact.
 * No device I/O. */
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
static int checked_close(FILE*f){
 if(!f){fprintf(stderr,"FAIL: fclose(NULL) during boot\n");exit(71);}
 return fclose(f);
}
#define fclose checked_close
#include "render.h"
#include <fcntl.h>
#include <io.h>
static const wchar_t*link_diagnostic(void){return L"等待手机接入";}
static void link_switch(void){(void)active;}
static long long bj(int y,int m,int d,int hh,int mm,int ss){
 return kd_days_from_civil(y,m,d)*86400LL+hh*3600+mm*60+ss-28800;
}
static void setnow(long long t){
 char b[64];snprintf(b,sizeof b,"KD32_NOW=%lld",t);_putenv(b);
}
static void fresh(long long wall,long long ms){
 remove("focus35.dat");remove("focus35.tmp");remove("focus35.dat.tmp");
 setnow(wall);focus_boot(ms);
}
static void check(int cond,const char*what){if(!cond){fprintf(stderr,"FAIL %s\n",what);exit(1);}}
int main(void){
 long day1=kd_days_from_civil(2027,3,1),day2=day1+1,day3=day2+1;
 /* Defaults: READY, 25 min, no history, no files created. */
 fresh(bj(2027,3,1,9,0,0),1000);
 check(focus_state==READY&&duration_minutes==25&&remaining_ms==1500000LL,"defaults");
 check(focus_today_minutes()==0&&focus_today_sessions()==0,"default stats");
 struct stat st;check(stat("daily.dat",&st)!=0,"health file not created by focus");
 printf("PASS defaults READY/25min, zero stats, separate focus35.dat\n");
 /* Cross-day: 23:50 + 25 min split 10 min / 15 min, completion belongs to day2. */
 fresh(bj(2027,3,1,23,50,0),1000);
 focus_touch(500,790);
 check(focus_state==RUNNING,"start cross-day");
 setnow(bj(2027,3,1,23,55,0));focus_tick(1000+300000);
 check(focus_day_minutes(day1)==5&&focus_day_minutes(day2)==0,"23:55 minute");
 setnow(bj(2027,3,2,0,0,30));focus_tick(1000+630000);
 check(focus_day_minutes(day1)==10&&focus_day_minutes(day2)==0,"midnight split seconds");
 setnow(bj(2027,3,2,0,15,0));focus_tick(1000+1500000);
 check(focus_state==FINISHED,"cross-day finished");
 check(focus_day_minutes(day1)==10&&focus_day_minutes(day2)==15,"cross-day 10+15 minutes");
 check(focus_day_sessions(day1)==0&&focus_day_sessions(day2)==1,"completion on finishing day");
 check(focus_today_minutes()==15&&focus_today_sessions()==1,"today view");
 printf("PASS cross-midnight split 10+15 min, completion counted on finishing day\n");
 /* Pause excludes wall time; resume completes with exactly the active 25 min. */
 fresh(bj(2027,3,2,9,0,0),0);
 focus_touch(500,790);
 setnow(bj(2027,3,2,9,5,0));focus_tick(300000);
 check(focus_day_minutes(day2)==5&&focus_state==RUNNING,"5 min credited");
 focus_touch(500,790);
 check(focus_state==PAUSED&&remaining_ms==1200000LL,"paused 20 min remaining");
 setnow(bj(2027,3,2,9,15,0));focus_tick(300000);
 check(focus_day_minutes(day2)==5,"paused time excluded");
 focus_touch(500,790);
 setnow(bj(2027,3,2,9,35,0));focus_tick(1500000);
 check(focus_state==FINISHED&&focus_day_minutes(day2)==25&&focus_day_sessions(day2)==1,"resume completion");
 printf("PASS pause excludes 10 min, completion totals 25 min and 1 session\n");
 /* Early end credits elapsed minutes but never a completion. */
 fresh(bj(2027,3,2,10,0,0),0);
 focus_touch(500,790);
 setnow(bj(2027,3,2,10,10,0));focus_tick(600000);
 focus_touch(950,790);
 check(focus_state==READY&&focus_day_minutes(day2)==10,"early end credits elapsed minutes");
 check(focus_day_sessions(day2)==0,"early end adds no session");
 setnow(bj(2027,3,2,10,10,0));focus_boot(0);
 check(focus_state==READY&&focus_day_minutes(day2)==10&&focus_day_sessions(day2)==0,"early end persisted across restart");
 printf("PASS early end: elapsed minutes credited, completion not counted, restart stable\n");
 /* Restart while RUNNING: no double credit, finishes at 25 min once. */
 fresh(bj(2027,3,3,11,0,0),0);
 focus_touch(500,790);
 setnow(bj(2027,3,3,11,10,0));focus_tick(600000);
 check(focus_day_minutes(day3)==10&&focus_day_sessions(day3)==0,"running 10 min");
 setnow(bj(2027,3,3,11,10,0));focus_boot(0);
 check(focus_state==RUNNING&&focus_day_minutes(day3)==10,"restart mid-run does not double credit");
 check(remaining_ms==900000LL&&focus_now==0,"restart remaining 15 min");
 setnow(bj(2027,3,3,11,25,0));focus_tick(900000);
 check(focus_state==FINISHED&&focus_day_minutes(day3)==25&&focus_day_sessions(day3)==1,"finish after restart");
 setnow(bj(2027,3,3,11,25,0));focus_boot(0);
 check(focus_state==FINISHED&&focus_day_minutes(day3)==25&&focus_day_sessions(day3)==1,"second restart no duplicate");
 setnow(bj(2027,3,3,11,25,0));focus_boot(0);
 check(focus_day_minutes(day3)==25&&focus_day_sessions(day3)==1,"third restart no duplicate");
 printf("PASS restart mid-run and after finish: 25 min/1 session, never duplicated\n");
 /* Restart while PAUSED keeps remaining and does not count pause. */
 fresh(bj(2027,3,3,12,0,0),0);
 focus_touch(500,790);
 setnow(bj(2027,3,3,12,5,0));focus_tick(300000);
 focus_touch(500,790);
 check(focus_state==PAUSED&&remaining_ms==1200000LL,"paused before restart");
 setnow(bj(2027,3,3,13,0,0));focus_boot(0);
 check(focus_state==PAUSED&&remaining_ms==1200000LL&&focus_day_minutes(day3)==5&&focus_day_sessions(day3)==0,"paused restart");
 focus_touch(500,790);setnow(bj(2027,3,3,13,20,0));focus_tick(1200000);
 check(focus_state==FINISHED&&focus_day_minutes(day3)==25&&focus_day_sessions(day3)==1,"paused resume completion");
 printf("PASS restart while PAUSED: pause not credited, resume completes exactly once\n");
 /* Corrupt file falls back to safe defaults. */
 remove("focus35.dat");FILE*bad=fopen("focus35.dat","wb");fputs("not-a-focus-file",bad);fclose(bad);
 setnow(bj(2027,3,4,9,0,0));focus_boot(0);
 check(focus_state==READY&&duration_minutes==25&&focus_day_minutes(day3)==0,"corrupt file defaults");
 fprintf(stderr,"(corrupt focus35.dat ignored)\n");
 printf("PASS corrupt focus35.dat rejected; defaults READY/25/zero stats\n");
 printf("FOCUS35 TEST PASS\n");
 return 0;
}
