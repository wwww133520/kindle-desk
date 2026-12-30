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
static int runs,clears;static unsigned char panel[1072][1448];
static unsigned char scratch[1072][1448];
#define TEST_COPY
static void test_copy(int x,int y,int w,int h){
 for(int j=1072-x-w;j<1072-x;j++)memcpy(panel[j]+y,scratch[j]+y,h);
}
static void io(void*p,int n,int out){
  Rect*r=p;runs+=n/8;
  for(int i=0;i<n/8;i++){
   assert(r[i].x+r[i].w<=1072&&r[i].y+r[i].h<=1448);
   for(int j=0;j<r[i].w;j++)memset(scratch[1071-r[i].x-j]+r[i].y,gc==1,r[i].h);
 }
}
static void cleararea(int x,int y,int w,int h){clears++;memset(panel,0,sizeof panel);}
#include "render.h"
#include <fcntl.h>
#include <io.h>
static const wchar_t*link_diagnostic(void){return L"等待手机接入";}
static void link_switch(void){active=!active;strcpy(address,"http://192.168.1.25:8828");strcpy(pin,"582613");}

#include <assert.h>

#include "hold.h"
int main(void){
 Hold h={0};assert(!update(&h,1,1,1,1));assert(!update(&h,2999,2,1,0));assert(!h.start);
 assert(!update(&h,4000,1,1,1));assert(!update(&h,6999,0,1,1));assert(update(&h,7000,0,1,1));
 backing=7;init_items();notes_boot();battery=100;charging=1;signal_db=-59;
 for(style=0;style<3;style++){
  time_t t=1798128000;int max=0;
  paint(t,1,0,1);
  for(int i=1;i<=1440;i++){
   clears=runs=0;int full=i%30==0;
   paint(t+60*i,full,0,1);assert(!clears&&runs);if(full)assert(copies==1);else assert(area_sent<1448*1072/2);
    if(!full&&area_sent>max)max=area_sent;
    if(memcmp(panel,frames[front],sizeof panel)){
     int found=0;
     for(int yy=0;yy<1072&&!found;yy++)for(int xx=0;xx<1448;xx++)if(panel[yy][xx]!=frames[front][yy][xx]){
      fprintf(stderr,"MISMATCH style=%d i=%d full=%d row=%d col=%d panel=%d frame=%d oldframe=%d runs=%d copies=%d area=%d\n",style,i,full,yy,xx,panel[yy][xx],frames[front][yy][xx],frames[front^1][yy][xx],runs,copies,area_sent);
      found=1;break;
     }
     fflush(stderr);assert(!memcmp(panel,frames[front],sizeof panel));
    }
   if(!full){assert(!memcmp(frames[0][596],frames[1][596],329*1448));
    for(int j=135;j<545;j++)assert(!memcmp(frames[0][j]+930,frames[1][j]+930,518));}
  }
  printf("peak partial area %.2f%%\n",max*100./1448/1072);runs=0;paint(t+86400,0,0,1);assert(!runs);
  printf("PASS style %d 1440 minutes, unchanged weather and notes, 48 periodic copies, no visible clears, exact panel\n",style);
 }
}
