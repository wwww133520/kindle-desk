/* Offline helper for V35 weather-cache/isolation tests. No device I/O. */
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
#include "weather35.h"
#include <fcntl.h>
#include <io.h>
static const wchar_t*link_diagnostic(void){return L"等待手机接入";}
static void link_switch(void){active=!active;strcpy(address,"http://192.168.1.25:8828");strcpy(pin,"582613");}
int main(int argc,char**argv){
 setbuf(stdout,NULL);
 if(argc<2)return 2;
 if(!strcmp(argv[1],"finish")){
  if(argc<7)return 2;
  city_id=atoi(argv[2]);city_generation=(unsigned)strtoul(argv[3],NULL,10);
  int fc=atoi(argv[4]);unsigned fg=(unsigned)strtoul(argv[5],NULL,10);int ok=atoi(argv[6]);
  int r=weather_finish(fc,fg,ok);
  printf("result=%d offline=%d city=%d gen=%u\n",r,offline,city_id,city_generation);
  return 0;
 }
 loadstate();init_items();notes_boot();focus_boot(0);
 if(!strcmp(argv[1],"url")){if(argc<3)return 2;char url[512];weather_url(atoi(argv[2]),url,sizeof url);puts(url);return 0;}
 if(!strcmp(argv[1],"hash")){
  if(argc<5)return 2;
  page=atoi(argv[2]);style=atoi(argv[3]);
  paint((time_t)atoll(argv[4]),1,1,1);
  uint32_t h=2166136261u;
  for(int y=0;y<1072;y++)for(int x=0;x<1448;x++){h^=frames[front][y][x];h*=16777619u;}
  printf("%08x city=%d\n",h,city_id);return 0;
 }
 return 2;
}
