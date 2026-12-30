#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef uint32_t U;
typedef struct {uint16_t x,y,w,h;} Rect;
static U win,gc;
#define SEND(a) (void)(a)
static void io(void*p,int n,int out){Rect*r=p;for(int i=0;i<n/8;i++)assert(r[i].x+r[i].w<=1072&&r[i].y+r[i].h<=1448);}
static void cleararea(int x,int y,int w,int h){}
#include "render.h"
#include <fcntl.h>
#include <io.h>
static const wchar_t*link_diagnostic(void){return L"等待手机接入";}
static void link_switch(void){active=!active;strcpy(address,"http://192.168.1.25:8828");strcpy(pin,"582613");}

#include <assert.h>
int main(void){
 focus_tick(1000);
 tap(1176,995,0,0,20811);assert(page==6);
 focus_touch(244,600);assert(duration_minutes==15);
 focus_touch(485,600);assert(duration_minutes==25);
 focus_touch(723,600);assert(duration_minutes==45);
 for(int i=0;i<200;i++)focus_touch(960,600);
 assert(duration_minutes==1);
 focus_touch(500,790);tap(100,996,0,0,20811);assert(page==0);
 focus_tick(22000);tap(720,71,0,0,20811);assert(page==6);
 focus_touch(500,790);focus_tick(100000);assert(remaining_ms==39000&&focus_state==PAUSED);
 focus_touch(500,790);focus_tick(138999);assert(focus_state==RUNNING);
 focus_tick(139000);assert(focus_state==FINISHED);
 focus_touch(950,790);assert(focus_state==READY);
 for(int i=0;i<200;i++)focus_touch(1200,600);
 assert(duration_minutes==180);
 wellness_load(20811,0);cups=0;goal=8;interval=60;
 wellness_tap(560,405);assert(cups==1);wellness_tap(255,405);assert(cups==0);
 wellness_tap(560,405);wellness_load(20811,0);assert(cups==1);
 wellness_tick(20811,3600000);assert(move_alert);focus_now=3600000;
 wellness_tap(985,710);assert(!move_alert);wellness_tick(20812,4200000);assert(move_alert&&!cups);
 layout_tap(300,820);layout_tap(1250,354);assert(home_y(150)==561);
 layout_tap(720,354);assert(home_y(150)==150);layout_tap(300,820);
 assert(!save_error);
 for(int i=1;i<=30;i++){wellness_tap(560,405);assert(cups==1);wellness_tick(20812+i,5000000);assert(!cups&&!save_error);}
 init_items();notes_boot();
 for(int i=0;i<1000;i++){int k=i%8;tap(k*181+90,991,0,0,20842);assert(page==k);if(i<100){theme^=1;theme_apply();}paint(1798183200,1,1,0);}
 page=0;
 for(int a=0;a<3;a++)for(int b=0;b<3;b++)if(a!=b){
 order[0]=a;order[1]=b;order[2]=3-a-b;
 for(int m=1;m<=7;m++){
 visible_rows=m;
 for(int s=0;s<3;s++){style=s;paint(1798183200,1,1,0);assert(!y_offset);}
 int y=135;for(int i=0;i<3;i++){int k=order[i];if(m&(1<<k)){for(int j=0;j<heights[k];j++)assert(home_y(y++)==tops[k]+j);}}
 assert(home_y(y)==-1);
 }}
 puts("PASS focus, water, movement, 30 days, 1000 navigation, 100 themes, 126 layouts & bounds");
}

