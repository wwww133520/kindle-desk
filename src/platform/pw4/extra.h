#include <locale.h>
#include <sys/wait.h>
static void cleararea(int x,int y,int w,int h){

 U a[]={61|(4<<16),win,(U)(1072-y-h)|((U)x<<16),(U)h|((U)w<<16)};SEND(a);
}
#include "render.h"
#include "weather35.h"
static pid_t fetch;
static int fetch_city=-1;
static unsigned fetch_generation;
static long long next;
static int tick(void){
 if(fetch){
  int st=0;
  if(waitpid(fetch,&st,WNOHANG)==fetch){
  int fc=fetch_city;unsigned fg=fetch_generation;fetch=0;fetch_city=-1;
  return weather_finish(fc,fg,WIFEXITED(st)&&!WEXITSTATUS(st));}
  }else if(now()>=next){
  int fc=city_id;char tmp[40],url[512];
  weather_tmp_path(fc,tmp,sizeof tmp);
  weather_url(fc,url,sizeof url);
  next=now()+rates[rate]*60000;fetch=fork();
  if(!fetch){
  execl("/usr/bin/curl","curl","-fsS","--max-time","18","--connect-timeout","8","--max-filesize","16383","-o",tmp,url,(char*)0);
  _exit(127);}
  if(fetch<0){fetch=0;return 0;}
  fetch_city=fc;fetch_generation=city_generation;
 }
 return 0;
}
static void guard(void){
 int p[2];if(pipe(p))return;
 fcntl(p[1],F_SETFD,FD_CLOEXEC);
 pid_t pid=fork();
 if(pid==0){
 close(p[1]);dup2(p[0],0);close(p[0]);
 execl("/bin/sh","sh","./power.sh",(char*)0);_exit(127);}
 close(p[0]);if(pid<0)close(p[1]);
}
