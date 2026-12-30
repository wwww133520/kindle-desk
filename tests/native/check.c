#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef uint32_t U;
typedef struct {uint16_t x,y,w,h;} Rect;
static U win,gc;
#define SEND(a) (void)(a)
static void io(void*p,int n,int out){fwrite(p,1,n,stdout);}
static void cleararea(int x,int y,int w,int h){}
#include "render.h"
#include <fcntl.h>
#include <io.h>
static const wchar_t*link_diagnostic(void){return L"等待手机接入";}
static void link_switch(void){active=!active;strcpy(address,"http://192.168.1.25:8828");strcpy(pin,"582613");}
int main(int argc,char**argv){_setmode(_fileno(stdout),_O_BINARY);loadstate();init_items();notes_boot();focus_boot(0);if(argc==2){strcpy(notes.note[0].title,"123");return !(notes_save(&notes)&&kd_save_plan(&plan));}page=atoi(argv[2]);if(page==3&&argc>4){link_switch();manage=1;if(argc>5&&!strcmp(argv[5],"closed"))active=0;}style=atoi(argv[3]);if(getenv("CHECK_THEME_DARK"))theme=1;if(page==1)hourly=argc>4;if(page==4&&argc>4)span=atoi(argv[4]);paint(atoll(argv[1]),1,1,0);return 0;}

