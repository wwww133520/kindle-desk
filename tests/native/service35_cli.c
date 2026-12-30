/* Windows harness that compiles and exercises the REAL production service.h
 * HTTP parser + api() + notes32.dat store against raw HTTP bytes.  POSIX
 * socket syscalls are shimmed in memory; no Kindle / no network is touched.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
typedef uint32_t U;
typedef struct {uint16_t x,y,w,h;} Rect;
static U win,gc;
static void io(void*p,int n,int out){(void)p;(void)n;(void)out;}
static void cleararea(int x,int y,int w,int h){(void)x;(void)y;(void)w;(void)h;}
#define SEND(a) (void)(a)
#include "win.h"
#include "render.h"

/* ---- POSIX socket shims just sufficient for service.h on Windows ---- */
#ifndef AF_INET
#define AF_INET 2
#endif
#ifndef SOCK_STREAM
#define SOCK_STREAM 1
#endif
#define SOCK_DGRAM 2
#ifndef SOCK_NONBLOCK
#define SOCK_NONBLOCK 0x800
#endif
#ifndef SOCK_CLOEXEC
#define SOCK_CLOEXEC 0x80000
#endif
#ifndef SOL_SOCKET
#define SOL_SOCKET 0xffff
#endif
#ifndef SO_REUSEADDR
#define SO_REUSEADDR 4
#endif
#ifndef POLLIN
#define POLLIN 1
#endif
#define MSG_PEEK 2
#define MSG_DONTWAIT 0x40
#define MSG_NOSIGNAL 0
#define INET_ADDRSTRLEN 16
#ifndef EWOULDBLOCK
#define EWOULDBLOCK EAGAIN
#endif
typedef unsigned int socklen_t;
struct in_addr {uint32_t s_addr;};
struct sockaddr_in {uint16_t sin_family,sin_port;struct in_addr sin_addr;unsigned char sin_zero[8];};
struct pollfd {int fd;short events,revents;};
#ifndef WIFEXITED
#define WIFEXITED(s) (((s)&0x7f)==0)
#define WEXITSTATUS(s) (((s)>>8)&0xff)
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#ifndef FD_CLOEXEC
#define FD_CLOEXEC 1
#endif
#ifndef F_SETFD
#define F_SETFD 2
#endif
#ifndef F_SETFL
#define F_SETFL 4
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK 0x4000
#endif

static int fake_socket(int a,int b,int c){(void)a;(void)b;(void)c;return -1;}
static int fake_connect(int a,const void*b,unsigned int c){(void)a;(void)b;(void)c;return -1;}
static int fake_getsockname(int a,void*b,socklen_t*c){(void)a;(void)b;(void)c;return -1;}
static int fake_setsockopt(int a,int b,int c,const void*d,socklen_t e){(void)a;(void)b;(void)c;(void)d;(void)e;return 0;}
static int fake_bind(int a,const void*b,socklen_t c){(void)a;(void)b;(void)c;return 0;}
static int fake_listen(int a,int b){(void)a;(void)b;return 0;}
static int fake_accept(int a,void*b,socklen_t*c){(void)a;(void)b;(void)c;return -1;}
static int fake_poll(struct pollfd*p,int n,int t){(void)p;(void)n;(void)t;return 0;}
static int fake_fcntl(int fd,int cmd,...){(void)fd;(void)cmd;return 0;}
static int fake_pipe(int*p){(void)p;return -1;}
static unsigned int fake_alarm(unsigned int s){(void)s;return 0;}
static pid_t fake_fork(void){return -1;}
static int fake_pid_ok;
static pid_t fake_waitpid(pid_t a,int*b,int c){(void)c;if(fake_pid_ok){if(b)*b=0;return a;}return -1;}
static int fake_setsid(void){return -1;}
static int fake_execl(const char*a,const char*b,...){(void)a;(void)b;return -1;}
static void fake_exit(int n){(void)n;abort();}
static int fake_read(int a,void*b,unsigned int c){(void)a;(void)b;(void)c;return -1;}
static uint32_t fake_inet_addr(const char*s){(void)s;return 0;}
static const char* fake_inet_ntop(int a,const void*b,char*c,socklen_t d){(void)a;(void)b;(void)c;(void)d;return NULL;}
static uint16_t fake_htons(uint16_t x){return x;}
static uint32_t fake_ntohl(uint32_t x){return x;}
#define socket fake_socket
#define connect fake_connect
#define getsockname fake_getsockname
#define setsockopt fake_setsockopt
#define bind fake_bind
#define listen fake_listen
#define accept fake_accept
#define poll fake_poll
#define fcntl fake_fcntl
#define pipe fake_pipe
#define fork fake_fork
#define waitpid fake_waitpid
#define setsid fake_setsid
#define execl fake_execl
#define _exit fake_exit
#define read fake_read
#define inet_addr fake_inet_addr
#define inet_ntop fake_inet_ntop
#define htons fake_htons
#define ntohl fake_ntohl
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define strtok_r strtok_s

static long long sim_now;
static long long now(void){return sim_now;}
static int failures;
static const unsigned char*test_req;static int test_req_len,test_req_pos;
static unsigned char test_resp[65536];static int test_resp_len;
static int test_closed,test_chunk;
static int fake_recv(int fd,void*buf,int n,int flags){(void)fd;(void)flags;int left=test_req_len-test_req_pos;if(left<=0)return 0;if(test_chunk&&n>test_chunk)n=test_chunk;if(n>left)n=left;memcpy(buf,test_req+test_req_pos,n);test_req_pos+=n;return n;}
static int fake_send(int fd,const void*buf,int n,int flags){(void)fd;(void)flags;if(test_resp_len+n>(int)sizeof test_resp)n=(int)sizeof test_resp-test_resp_len;if(n>0){memcpy(test_resp+test_resp_len,buf,n);test_resp_len+=n;}return n;}
static int fake_close(int fd){(void)fd;test_closed++;return 0;}
#define recv fake_recv
#define send fake_send
#define close fake_close
#define alarm fake_alarm

#include "service.h"

static int lifecycle(void){
 setbuf(stdout,NULL);
 loadstate();init_items();notes_boot();focus_boot(0);
 sim_now=1000000;
 for(int i=0;i<MGMT_SLOTS;i++)mgmt[i].fd=-1;
 /* A healthy management session is left untouched by serve(). */
 active=manage=1;server=44;expiry=sim_now+600000;failures=0;strcpy(pin,"582613");
 serve();
 if(!active||server!=44||!pin[0]||expiry!=sim_now+600000){fprintf(stderr,"healthy serve changed state\n");return 1;}
 /* Expiry: close listener + accepted connections, clear pin, remove rule. */
 active=manage=1;server=42;expiry=sim_now;strcpy(pin,"123456");failures=0;
 mgmt[0].fd=50;mgmt[1].fd=51;mgmt[2].fd=-1;mgmt[3].fd=-1;
 mgmt_fw_on=1;mgmt_fw_watch=77;mgmt_fw_pipe=-1;fake_pid_ok=1;test_closed=0;
 serve();
 if(active||manage||server!=-1||pin[0]||mgmt[0].fd!=-1||mgmt[1].fd!=-1||mgmt_stage!=MGMT_WAIT||mgmt_fw_on||test_closed<3){fprintf(stderr,"expiry cleanup failed active=%d server=%d pin=%d fd0=%d fd1=%d closed=%d fw=%d\n",active,server,(int)pin[0],mgmt[0].fd,mgmt[1].fd,test_closed,mgmt_fw_on);return 2;}
 /* User closes management via link_switch(): same listener/connection cleanup. */
 active=manage=1;server=43;expiry=sim_now+1000;strcpy(pin,"654321");failures=0;
 mgmt[0].fd=52;mgmt[1].fd=-1;mgmt_fw_on=0;test_closed=0;
 link_switch();
 if(active||manage||server!=-1||pin[0]||mgmt[0].fd!=-1||test_closed<2){fprintf(stderr,"close cleanup failed\n");return 3;}
 /* Repeated failures also stop listening and clear the temporary rule. */
 active=manage=1;server=45;expiry=sim_now+1000;failures=5;strcpy(pin,"111111");
 mgmt[0].fd=53;mgmt[1].fd=-1;mgmt_fw_on=0;test_closed=0;
 serve();
 if(active||manage||server!=-1||pin[0]||mgmt[0].fd!=-1||test_closed<2){fprintf(stderr,"failure cleanup failed\n");return 4;}
 failures=0;
 puts("lifecycle PASS expiry/close/failures stop listener, drop connections, clear pin, release temporary rule");
 return 0;
}
int main(int argc,char**argv){
 _setmode(_fileno(stdin),_O_BINARY);_setmode(_fileno(stdout),_O_BINARY);
 if(argc>=2&&!strcmp(argv[1],"lifecycle"))return lifecycle();
 if(argc<4)return 64;
 unsigned char*in=malloc(20000);if(!in)return 65;int n=fread(in,1,19999,stdin);test_req=in;test_req_len=n;test_req_pos=0;
 loadstate();init_items();notes_boot();focus_boot(0);
 const char*eh=getenv("SERVICE_HOST");snprintf(host,sizeof host,"%s",(eh&&*eh)?eh:"192.168.1.25:8828");strcpy(pin,"582613");revision=atoi(argv[1]);settings_revision=atoi(argv[2]);
 active=manage=1;sim_now=1000000;mgmt_stage=MGMT_ACCEPTED;test_closed=0;test_resp_len=0;
 const char*chunk=getenv("SERVICE_RECV_CHUNK");if(chunk)test_chunk=atoi(chunk);
 MgmtConn*c=&mgmt[0];memset(c,0,sizeof *c);c->fd=50;c->deadline=sim_now+3500;
 for(int calls=0;calls<2000&&mgmt[0].fd>=0&&test_resp_len==0;calls++)mgmt_io(0);
 FILE*out=fopen(argv[3],"wb");if(out){fwrite(test_resp,1,test_resp_len,out);fclose(out);}
 free(in);return 0;
}
