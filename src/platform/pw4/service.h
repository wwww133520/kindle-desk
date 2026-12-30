#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <strings.h>
#include "api.h"

/*
 * A phone browser may open several speculative connections before the real
 * request.  Each slot is independent so an idle connection can no longer
 * occupy the only request path.  The pairing check, exact Host same-origin
 * check and response bytes are still handled below in mgmt_io().
 */
#define MGMT_SLOTS 4
#define MGMT_TIMEOUT_MS 3500LL
#define MGMT_INPUT_MAX 12288
#define MGMT_REPLY_MAX 32768

enum { MGMT_WAIT, MGMT_ACCEPTED, MGMT_HTTP, MGMT_PAGE, MGMT_TLS, MGMT_TIMEOUT };

typedef struct {
 int fd,used,remaining,offset,page;
 long long deadline;
 char input[MGMT_INPUT_MAX+1],reply[MGMT_REPLY_MAX];
} MgmtConn;

static MgmtConn mgmt[MGMT_SLOTS] = {{.fd=-1},{.fd=-1},{.fd=-1},{.fd=-1}};
static int server=-1,mgmt_stage=MGMT_WAIT;
static long long expiry;
static char host[40];

/* Called by tasks() in items.h.  Only a fixed label, never request data. */
static const wchar_t*link_diagnostic(void){
 switch(mgmt_stage){
 case MGMT_ACCEPTED:return L"手机已接入";
 case MGMT_HTTP:return L"已收到请求";
 case MGMT_PAGE:return L"页面已发送";
 case MGMT_TLS:return L"疑似加密连接";
 case MGMT_TIMEOUT:return L"等待超时";
 default:return L"等待手机接入";
 }
}
static void mgmt_stage_set(int stage){
 if(mgmt_stage==stage)return;
 mgmt_stage=stage;dirty=1;
}
static void mgmt_drop(int i){
 if(mgmt[i].fd>=0)close(mgmt[i].fd);
 memset(&mgmt[i],0,sizeof mgmt[i]);mgmt[i].fd=-1;
}

/*
 * The stock Kindle INPUT chain drops new wlan0 connections, so the private
 * bind can never receive the phone's SYN.  User authorized one temporary,
 * strictly scoped exception while management is open: wlan0, IPv4 TCP, this
 * bound address, destination port 8828, source in the same private /24, NEW.
 * The rule is removed on close/expiry/failure.  A pipe-woken watchdog also
 * removes it if this process exits or crashes without running cleanup.
 */
static char mgmt_fw_net[24],mgmt_fw_ip[40];
static int mgmt_fw_on,mgmt_fw_pipe=-1,mgmt_fw_atexit;
static pid_t mgmt_fw_watch=-1;
static int mgmt_fw_exec(int add){
 pid_t p=fork();
 if(p<0)return -1;
 if(p==0){
  if(add)
   execl("/usr/sbin/iptables","iptables","-I","INPUT","1","-i","wlan0","-p","tcp","-m","tcp","-s",mgmt_fw_net,"-d",mgmt_fw_ip,"--dport","8828","-m","state","--state","NEW","-j","ACCEPT",(char*)0);
  else
   execl("/usr/sbin/iptables","iptables","-D","INPUT","-i","wlan0","-p","tcp","-m","tcp","-s",mgmt_fw_net,"-d",mgmt_fw_ip,"--dport","8828","-m","state","--state","NEW","-j","ACCEPT",(char*)0);
  _exit(127);
 }
 int st=0;
 while(waitpid(p,&st,0)<0){if(errno!=EINTR)return -1;}
 return WIFEXITED(st)?WEXITSTATUS(st):-1;
}
static int mgmt_fw_reap(void){
 if(mgmt_fw_pipe>=0){close(mgmt_fw_pipe);mgmt_fw_pipe=-1;}
 if(mgmt_fw_watch<=0){mgmt_fw_watch=-1;return -1;}
 pid_t w=mgmt_fw_watch;mgmt_fw_watch=-1;
 int st=0;pid_t r;
 do{r=waitpid(w,&st,0);}while(r<0&&errno==EINTR);
 return r==w&&WIFEXITED(st)?WEXITSTATUS(st):-1;
}
static void mgmt_fw_close(void){
#ifdef MGMT_DIAG
 printf("dbg fw_close enter on=%d watch=%d pipe=%d\n",mgmt_fw_on,(int)mgmt_fw_watch,mgmt_fw_pipe);
#endif
 if(!mgmt_fw_on)return;
 mgmt_fw_on=0;
 int rc=mgmt_fw_reap();
#ifdef MGMT_DIAG
 printf("dbg fw_close after_reap rc=%d\n",rc);
#endif
 if(rc){
  rc=mgmt_fw_exec(0);
  if(rc){printf("mgmt diag inbound-cleanup-failed rc=%d\n",rc);return;}
 }
 puts("mgmt diag inbound-removed");
}
static int mgmt_fw_open(const char*net,const char*ip){
 snprintf(mgmt_fw_net,sizeof mgmt_fw_net,"%s",net);
 snprintf(mgmt_fw_ip,sizeof mgmt_fw_ip,"%s",ip);
 int p[2];if(pipe(p))return -1;
 if(fcntl(p[1],F_SETFD,FD_CLOEXEC)<0){close(p[0]);close(p[1]);return -1;}
 pid_t w=fork();
 if(w<0){close(p[0]);close(p[1]);return -1;}
 if(w==0){
  close(p[1]);alarm(0);setsid();
  for(int f=3;f<256;f++)if(f!=p[0])close(f);
  char b[16];while(read(p[0],b,sizeof b)>0){}
  close(p[0]);
  _exit(mgmt_fw_exec(0)==0?0:1);
 }
 close(p[0]);mgmt_fw_pipe=p[1];mgmt_fw_watch=w;
 if(!mgmt_fw_atexit&&!atexit(mgmt_fw_close))mgmt_fw_atexit=1;
 int rc=mgmt_fw_exec(1);
 if(rc){
  if(mgmt_fw_reap()||mgmt_fw_exec(0))return -1;
  return -1;
 }
 mgmt_fw_on=1;
#ifdef MGMT_DIAG
 puts("dbg fw_open_ok on=1");
#endif
 return 0;
}
static void stop_link(void){
#ifdef MGMT_DIAG
 printf("dbg stop_link enter on=%d active=%d manage=%d\n",mgmt_fw_on,active,manage);
#endif
 mgmt_fw_close();
 for(int i=0;i<MGMT_SLOTS;i++)mgmt_drop(i);
 if(server>=0)close(server);server=-1;mgmt_stage=MGMT_WAIT;
 active=manage=0;dirty=1;memset(pin,0,sizeof pin);
#ifdef MGMT_DIAG
 printf("dbg stop_link done on=%d active=%d manage=%d\n",mgmt_fw_on,active,manage);
#endif
}
static void link_switch(void){
 if(active){stop_link();return;}
 for(int i=0;i<MGMT_SLOTS;i++)mgmt_drop(i);
 mgmt_stage=MGMT_WAIT;
 address[0]=0;failures=0;
 struct sockaddr_in a={.sin_family=AF_INET,.sin_port=htons(53),.sin_addr.s_addr=inet_addr("1.1.1.1")};
 int s=socket(AF_INET,SOCK_DGRAM,0);if(s<0)return;
 socklen_t size=sizeof a;
 int ok=!connect(s,(void*)&a,sizeof a)&&!getsockname(s,(void*)&a,&size);close(s);
 unsigned addr=ntohl(a.sin_addr.s_addr);
 if(!ok||!((addr>>24)==10||(addr>>16)==0xc0a8||(addr>>20)==0xac1)){puts("no private IPv4 route");return;}
 unsigned randoms[2];int f=open("/dev/urandom",O_RDONLY);
 if(f<0)return;
 int got=read(f,randoms,sizeof randoms);close(f);if(got!=sizeof randoms)return;
 snprintf(pin,sizeof pin,"%06u",randoms[0]%1000000);revision=randoms[1]>>1;
 server=socket(AF_INET,SOCK_STREAM|SOCK_NONBLOCK|SOCK_CLOEXEC,0);if(server<0)return;
 int yes=1;setsockopt(server,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes);
 a.sin_port=htons(8828);
 if(bind(server,(void*)&a,sizeof a)||listen(server,MGMT_SLOTS)){
  int e=errno;perror("listen");printf("mgmt diag listen-failed errno=%d\n",e);stop_link();return;}
 char ip[INET_ADDRSTRLEN],net[24];
 if(!inet_ntop(AF_INET,&a.sin_addr,ip,sizeof ip)){stop_link();return;}
 snprintf(net,sizeof net,"%u.%u.%u.%u/24",(addr>>24)&255u,(addr>>16)&255u,(addr>>8)&255u,addr&255u);
 if(mgmt_fw_open(net,ip)){puts("mgmt diag inbound-allow-failed");stop_link();return;}
 snprintf(host,sizeof host,"%s:8828",ip);snprintf(address,sizeof address,"http://%s",host);
 active=1;expiry=now()+600000;dirty=1;
 puts("mgmt diag inbound-allow");puts("mgmt diag listen");puts("management opened");
}
/* Only an unused, accepted connection is reclaimable.  Partial requests and
   replies are never displaced. */
static int mgmt_idle(void){
 int v=-1;
 for(int i=0;i<MGMT_SLOTS;i++){
  if(mgmt[i].fd<0||mgmt[i].used||mgmt[i].remaining)continue;
  char byte;int n=recv(mgmt[i].fd,&byte,1,MSG_PEEK|MSG_DONTWAIT);
  if(n>0||(n<0&&errno!=EAGAIN&&errno!=EWOULDBLOCK))continue;
  if(v<0||mgmt[i].deadline<mgmt[v].deadline)v=i;
 }
 return v;
}
static int mgmt_waiting(void){
 struct pollfd p={.fd=server,.events=POLLIN};
 return poll(&p,1,0)>0&&(p.revents&POLLIN);
}
static int mgmt_add(int i,int fd){
 if(fcntl(fd,F_SETFL,O_NONBLOCK)<0||fcntl(fd,F_SETFD,FD_CLOEXEC)<0){close(fd);return 0;}
 if(mgmt[i].fd>=0)mgmt_drop(i);
 memset(&mgmt[i],0,sizeof mgmt[i]);mgmt[i].fd=fd;mgmt[i].deadline=now()+MGMT_TIMEOUT_MS;
 if(mgmt_stage==MGMT_WAIT||mgmt_stage==MGMT_TIMEOUT)mgmt_stage_set(MGMT_ACCEPTED);
 puts("mgmt diag accept");return 1;
}
static void mgmt_accept(void){
 for(int i=0;i<MGMT_SLOTS;i++){
  if(mgmt[i].fd>=0)continue;
  int fd=accept(server,NULL,NULL);
  if(fd<0){if(errno!=EAGAIN&&errno!=EWOULDBLOCK)printf("mgmt diag accept-failed errno=%d\n",errno);return;}
  if(!mgmt_add(i,fd))return;
 }
 if(!mgmt_waiting())return;
 int i=mgmt_idle();if(i<0)return;
 int fd=accept(server,NULL,NULL);
 if(fd<0){if(errno!=EAGAIN&&errno!=EWOULDBLOCK)printf("mgmt diag accept-failed errno=%d\n",errno);return;}
 mgmt_add(i,fd);
}
static void mgmt_io(int i){
 MgmtConn*c=&mgmt[i];
 if(now()>c->deadline){
  if(mgmt_stage==MGMT_WAIT||mgmt_stage==MGMT_ACCEPTED)mgmt_stage_set(MGMT_TIMEOUT);
  puts("mgmt diag timeout");mgmt_drop(i);return;
 }
 if(!c->remaining){
  int n=recv(c->fd,c->input+c->used,MGMT_INPUT_MAX-c->used,0);
  if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK))return;
  if(n<=0){mgmt_drop(i);return;}
  c->used+=n;c->input[c->used]=0;
  /* TLS ClientHello record: suspicious HTTPS, not proof, and never logged
     beyond this fixed label.  Close it at once instead of waiting for a
     header terminator that will never arrive. */
  if(c->used>=2&&(unsigned char)c->input[0]==0x16&&(unsigned char)c->input[1]==0x03){
   puts("mgmt diag https?");
   if(mgmt_stage!=MGMT_PAGE&&mgmt_stage!=MGMT_HTTP)mgmt_stage_set(MGMT_TLS);
   mgmt_drop(i);return;
  }
  char*body=strstr(c->input,"\r\n\r\n");if(!body){if(c->used>4096)mgmt_drop(i);return;}
  int header=body-c->input+4;if(header>4096){mgmt_drop(i);return;}
  char lines[4100];memcpy(lines,c->input,header);lines[header]=0;
  int valid=0,key=0,length=-1;char*ctx=NULL;
  char*first=strtok_r(lines,"\r\n",&ctx);if(!first){mgmt_drop(i);return;}
  for(char*line=strtok_r(NULL,"\r\n",&ctx);line;line=strtok_r(NULL,"\r\n",&ctx)){
   if(!strncasecmp(line,"Host: ",6)&&!strcmp(line+6,host))valid=1;
   if(!strcasecmp(line,"X-Desk: 28"))key=1;
   if(!strncasecmp(line,"Content-Length: ",16)){
    long z=strtol(line+16,NULL,10);if(z<0||z>7000){mgmt_drop(i);return;}length=z;}
   if(!strncasecmp(line,"Transfer-Encoding:",18)){mgmt_drop(i);return;}
  }
   char out[API_OUT]={0};const char*data=out,*mime="text/plain";int status=403,opc=0;
  if(valid&&!strcmp(first,"GET / HTTP/1.1")){data=(const char*)html;mime="text/html";status=200;}
   else if(valid&&key&&length>=0&&!strcmp(first,"POST /tasks HTTP/1.1")){
    if(c->used<header+length)return;
    char*q=c->input+header,*ep=q+length,*n1=memchr(q,'\n',ep-q),*n2=n1?memchr(n1+1,'\n',ep-(n1+1)):NULL;
    if(n2&&n2+1<ep&&((n2[1]>='A'&&n2[1]<='Z')||(n2[1]>='a'&&n2[1]<='z')))opc=(unsigned char)n2[1];
    status=api(c->input+header,length,out);
  }
  if(mgmt_stage!=MGMT_PAGE)mgmt_stage_set(MGMT_HTTP);
   printf("mgmt diag http status=%d\n",status);
   if(opc)printf("mgmt diag post op=%c status=%d len=%d\n",opc,status,length);
  int len=strlen(data);
  int h=snprintf(c->reply,sizeof c->reply,"HTTP/1.1 %d Result\r\nContent-Type: %s; charset=utf-8\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\nReferrer-Policy: no-referrer\r\nConnection: close\r\nContent-Length: %d\r\n\r\n",status,mime,len);
  if(h+len>=(int)sizeof c->reply){mgmt_drop(i);return;}
  memcpy(c->reply+h,data,len);c->remaining=h+len;c->offset=0;
  c->page=status==200&&!strcmp(mime,"text/html");
 }
 int n=send(c->fd,c->reply+c->offset,c->remaining,MSG_NOSIGNAL);
 if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK))return;
 if(n<=0){mgmt_drop(i);return;}
 c->remaining-=n;c->offset+=n;
 if(!c->remaining){
  if(c->page){puts("mgmt diag page sent");mgmt_stage_set(MGMT_PAGE);}
  mgmt_drop(i);
 }
}
static void serve(void){
 if(!active)return;
 if(now()>=expiry||failures>=5){stop_link();return;}
 mgmt_accept();
 for(int i=0;i<MGMT_SLOTS;i++){
  if(mgmt[i].fd<0)continue;
  if(failures>=5||now()>=expiry){stop_link();return;}
  mgmt_io(i);
  if(failures>=5||now()>=expiry){stop_link();return;}
 }
}
