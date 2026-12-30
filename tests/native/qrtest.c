/* Outputs the pure QR matrix for a payload; used by tests/qr35_test.cjs. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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
static void link_switch(void){}
int main(int argc,char**argv){
 if(argc!=2||!kd_qr_make(argv[1]))return 2;
 for(int y=0;y<KD_QR_SIZE;y++){
  for(int x=0;x<KD_QR_SIZE;x++)putchar(kd_qr_dark(x,y)?'#':'.');
  putchar('\n');
 }
 return 0;
}
