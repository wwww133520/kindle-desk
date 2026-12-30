typedef struct{char title[101];unsigned char pixels[6720];} Item;
static Item list[5];
static int custom[5],manage,active;
static unsigned revision=1,settings_revision=1;
static char address[48],pin[12];
static const char*initial[]={"查看邮件","整理资料","核对工作进度","记录会议","计划明日工作"};
static void init_items(void){
 for(int i=0;i<5;i++){
 char name[24];snprintf(name,sizeof name,"note%d.bin",i);
 FILE*f=fopen(name,"rb");
 if(f){custom[i]=fread(&list[i],sizeof(Item),1,f)==1;fclose(f);}
 if(!custom[i])strcpy(list[i].title,initial[i]);
 list[i].title[100]=0;
 if(!list[i].title[0])done&=~(1<<i);
 }
}
static int edit_item(int i,const char*s,const unsigned char*p){
 Item v={0};strcpy(v.title,s);memcpy(v.pixels,p,sizeof v.pixels);
 char name[24];snprintf(name,sizeof name,"note%d.bin",i);
 FILE*f=fopen("note.tmp","wb");if(!f)return 0;
 int ok=fwrite(&v,sizeof v,1,f)==1;
 if(ok&&fflush(f))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(f)))ok=0;
#endif
 if(fclose(f)||!ok){remove("note.tmp");return 0;}
 int next=done&~(1<<i);
 if(!store_txn(style,done,rate,theme,i)){remove("note.tmp");return 0;}
 if(!store_prefs(style,next,rate,theme)){remove("note.tmp");remove("txn");return 0;}
 if(rename("note.tmp",name)){
  int back=store_prefs(style,done,rate,theme);
  remove("note.tmp");
  if(back)remove("txn");else done=next;
  return 0;
 }
 remove("txn");
 list[i]=v;custom[i]=1;done=next;return 1;
}
#include "notes.h"
static void raster_pixels(const unsigned char*pixels,int xleft,int top){
 for(int r=0;r<56;r++){
  const unsigned char*p=pixels+r*120;
  for(int x=0;x<960;){
  int a=x;while(x<960&&(p[x/8]&(1<<(x%8))))x++;
  if(x>a)box(xleft+a,top+r,x-a,1);x++;
  }
 }
}
static void raster(int i,int y){raster_pixels(list[i].pixels,80,y-28);}
static void link_switch(void);
static const wchar_t*link_diagnostic(void);
static void tasks(void){
 wchar_t b[80];
 if(manage){
 text(724,170,46,L"日常清单");
 if(active){
 /* Local QR: only the current LAN HTTP address, never the pairing code. */
 kd_qr_draw(address,68,210,10);
 text(253,622,36,L"扫码打开管理页");
 text(960,206,36,link_diagnostic());
 text(960,270,36,L"同一网络  或手动输入");
 for(int i=0;i<48;i++){b[i]=(unsigned char)address[i];if(!b[i])break;}
 text(960,344,36,b);
 swprintf(b,80,L"配对码   %06d",atoi(pin));text(960,418,36,b);
 text(960,492,28,L"仅限可信网络   10 分钟后自动关闭");
 text(960,548,28,L"二维码仅含当前地址");
 text(960,596,28,L"不含配对码");
 }else text(724,430,36,L"未连接  请重试");
 text(724,790,36,L"关闭管理");frame(566,736,316,105);return;
 }
 int order[KD32_MAX_NOTES],n=note_order(note_now(),order),total=note_count(),dn=note_done_count();
 for(int r=0;r<5&&r<n;r++){
 int i=order[r];KdNote*nt=&notes.note[i];int y=340+r*117;frame(150,y-24,48,48);
 if(nt->done)box(160,y-14,28,28);
 if(nt->bitmap_valid)raster_pixels(nt->pixels,80,y-28);
 else text(560,y,36,note_defaults[i<5?i:0]);
 if(nt->done)text(1250,y,36,L"已完成");
 else if(note_is_due(nt,note_now()))text(1250,y,36,L"提醒");
 else if(nt->pinned)text(1250,y,36,L"置顶");
 else if(nt->remind_at>0)text(1250,y,28,L"已稍后");
 box(145,y+55,1150,1);
 }
 if(!n)text(724,500,36,L"暂无便签");
 if(n>5){swprintf(b,80,L"另有 %d 项  手机管理页查看",n-5);text(724,895,28,b);}
 swprintf(b,80,L"日常清单     已完成 %d / %d",dn,total);text(440,208,46,b);
 text(1120,208,36,active?L"关闭管理":L"手机管理");frame(950,162,340,94);
}
