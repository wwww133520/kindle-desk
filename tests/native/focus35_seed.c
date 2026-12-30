/* Seed a completed 25-minute focus session for API F-line integration tests. */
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
static void link_switch(void){(void)active;}
int main(int argc,char**argv){
 if(argc<2)return 2;
 char b[64];snprintf(b,sizeof b,"KD32_NOW=%s",argv[1]);_putenv(b);
 focus_boot(0);
 if(focus_state!=READY){fprintf(stderr,"expected READY\n");return 3;}
 focus_touch(500,790);
 focus_tick(1500000);
 if(focus_state!=FINISHED||focus_today_minutes()!=25||focus_today_sessions()!=1){fprintf(stderr,"seed failed state=%d min=%d sess=%d\n",(int)focus_state,focus_today_minutes(),focus_today_sessions());return 4;}
 printf("seed F %d %d\n",focus_today_minutes(),focus_today_sessions());
 return 0;
}
