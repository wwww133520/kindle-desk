#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/file.h>
#include <fcntl.h>
#include <poll.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
typedef uint32_t U;
typedef unsigned char B;
typedef struct {uint16_t x,y,w,h;} Rect;
#include "touch.h"

static int fd;
static U win,gc;
static unsigned short u16(B*p){return p[0]+256*p[1];}
static U u32(B*p){return u16(p)|((U)u16(p+2)<<16);}
static long long now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000LL+t.tv_nsec/1000000;}
static void io(void *v,int n,int out){
 B*p=v;while(n){int k=out?write(fd,p,n):read(fd,p,n);if(k<=0){perror("X connection");exit(2);}p+=k;n-=k;}
}
#define SEND(a) io(a,sizeof(a),1)
#include "extra.h"
#include "status.h"
#include "service.h"
int main(void){
 setbuf(stdout,NULL);
 int lock=open("/tmp/pw4-desk23.lock",O_RDWR|O_CLOEXEC|O_CREAT|O_NOFOLLOW,0600);
 if(lock<0||flock(lock,LOCK_EX|LOCK_NB))return 1;
 setlocale(LC_ALL,"C.UTF-8");alarm(60);
 loadstate();init_items();notes_boot();focus_boot(now());
 fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);
 struct sockaddr_un a={.sun_family=AF_UNIX,.sun_path="/tmp/.X11-unix/X0"};
 if(connect(fd,(void*)&a,sizeof(a))){perror("X0");return 1;}
 B hello[12]={'l',0,11},e[32];SEND(hello);io(e,8,0);
 if(e[0]!=1){puts("X setup rejected");return 1;}
 int size=u16(e+6)*4;B *s=malloc(size);
 if(!s||size<32)return 1;
 io(s,size,0);
 int off=32+((u16(s+16)+3)&~3)+8*s[21];
 if(!s[20]||off+40>size||u16(s+18)<1003)return 1;
 B*r=s+off;U root=u32(r),white=u32(r+8),black=u32(r+12);
 win=u32(s+4);U mask=u32(s+8);
 printf("root %dx%d depth %d\n",u16(r+20),u16(r+22),r[38]);
 if(!mask||u16(r+20)!=1072||u16(r+22)!=1448){puts("unsupported screen");return 1;}
 U low=mask&-mask,rest=mask&~low;if(!low||!rest){puts("unsupported screen");return 1;}
 gc_black=win|low;gc_white=win|(rest&-rest);gc=theme?gc_white:gc_black;
 pix_white=white;pix_black=black;
 U create[]={1|(11<<16),win,root,0,1072|(1448<<16),1<<16,0,2|512|2048,(U)(theme?black:white),1,4|8|64|32768|65536};
 backing=win|low|(rest&-rest);
 U pixmap[]={53|((U)r[38]<<8)|(4<<16),backing,win,1072|(1448<<16)};
 U brush_black[]={55|(6<<16),gc_black,win,4|65536,black,0};
 U brush_white[]={55|(5<<16),gc_white,win,4,white};
 U map[]={8|(2<<16),win};SEND(create);SEND(pixmap);SEND(brush_black);SEND(brush_white);SEND(map);
 puts("Desk Clock");
 char name[80]={0};
 touch=open("/dev/input/event2",O_RDONLY|O_CLOEXEC|O_NONBLOCK);
 if(touch>=0 && (ioctl(touch,0x80504506UL,name)<0 || strncmp(name,"goodix-ts",9))){close(touch);touch=-1;}
 printf("touch=%d initial=%d\n",touch,contact());
 long long started=now(),redraw=0; time_t minute=-1; int visible=0;
 wellness_load((time(NULL)+KD_REGION_TZ_OFFSET_SECONDS)/86400,now());Hold hold={0};int px=0,py=0,pressed=0;long long down=0;
 while(1){
 alarm(60);
 focus_tick(now());
 static long long next_status;
 if(focus_now>=next_status){int b=battery,c=charging,s=signal_db;read_status();if(!next_status)printf("status sources: battery=%d charging=%d wifi=%d\n",battery>=0,charging>=0,signal_db!=-999);next_status=focus_now+60000;if(b!=battery||c!=charging||s!=signal_db)dirty=1;}
 if(hint_until&&focus_now>=hint_until){hint_until=0;dirty=1;}
 serve();if(!visible && now()-started>12000)return 4; if(request&&!fetch){next=0;request=0;}int changed=visible?tick():0; time_t utc=time(NULL);wellness_tick((utc+KD_REGION_TZ_OFFSET_SECONDS)/86400,focus_now);
 if(visible && (dirty||changed||minute!=utc/60||now()>=redraw)){
 int full=now()>=redraw||(minute+480)/1440!=(utc/60+480)/1440;
 paint(utc,full,changed,offline);
 static int samples;
 if(minute!=utc/60&&samples++<20)printf("update minute=%ld full=%d regions=%d pixels=%d\n",(long)(utc/60),full,copies,area_sent);
 minute=utc/60;if(full)redraw=now()+1800000;
 }
 struct pollfd p={fd,POLLIN,0};
 int ready=poll(&p,1,hold.start?40:active?80:250);
 if(ready<0)return 2;
 static int inside=1;int event=0;
 if(ready){
 io(e,32,0);int type=e[0]&127;
 if(!type){printf("X error %d request %d\n",e[1],e[10]);return 3;}
 if(type==17||type==18)return 0;
 if(type==12){
  if(!visible){guard();visible=1;redraw=0;}
  else if(initialized){copy_region(u16(e+8),u16(e+10),u16(e+12),u16(e+14));}
 }
 if(type>=4&&type<=6){
 int x=(int16_t)u16(e+24),y=(int16_t)u16(e+26);
 if(type==4&&e[1]==1&&!pressed){px=y;py=1071-x;pressed=1;down=now();}
 if(type==5&&e[1]==1&&pressed){
 pressed=0;if(!hold.start&&now()-down<1400&&px>=0&&px<1448&&py>=0&&py<1072)tap(px,py,y-px,1071-x-py,(time(NULL)+KD_REGION_TZ_OFFSET_SECONDS)/86400);}
 inside=x>=894&&x<1072&&y>=1110&&y<1448;
 if(type!=6){
 printf("event %d button %d %d %d contact=%d\n",type,e[1],x,y,contact());
 if(e[1]==1 || (type==4 && contact()==1))event=type==4?1:2;
 }
 }
 }
 if(pressed&&now()-down>1700)pressed=0;if(!hold.start&&!event)continue;
 long long prior=hold.start,stamp=now();
 int exiting=update(&hold,stamp,event,inside,contact());
 int seconds=hold.start?3-(int)((stamp-hold.start)/1000):0;
 if(prior&&!hold.start&&inside&&stamp-prior<600)hint_until=stamp+1800;
 if(seconds!=hold_seconds){hold_seconds=seconds;dirty=1;if(seconds)hint_until=0;}
 if(exiting){
 puts("hold exit");
 long long until=now()+1500;
 while(contact()==1 && now()<until)usleep(30000);
 return 0;
 }
 }
 puts("timeout exit");return 0;
}


