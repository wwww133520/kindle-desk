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
#include "win.h"
#include "render.h"
#include <fcntl.h>
#include <io.h>
static const wchar_t*link_diagnostic(void){return L"等待手机接入";}
static void link_switch(void){active=!active;strcpy(address,"http://192.168.1.25:8828");strcpy(pin,"582613");}

#include "api.h"
int main(int argc,char**argv){
 _setmode(_fileno(stdin),_O_BINARY);_setmode(_fileno(stdout),_O_BINARY);
 loadstate();init_items();notes_boot();focus_boot(0);strcpy(pin,"582613");revision=atoi(argv[1]);if(argc>2)settings_revision=atoi(argv[2]);
 char in[8000],out[API_OUT]={0};int n=fread(in,1,sizeof in,stdin);
 int status=api(in,n,out);printf("%d\n%s",status,out);return 0;
}
