#include "phone.h"
#define API_OUT 4096
static int failures;
static int note_title_ok(const char*s,int len){
 if(len<1||len>100)return 0;
 int visible=0;
 for(int i=0;i<len;i++){unsigned char c=(unsigned char)s[i];if(c<32||c==127)return 0;if(c!=' '&&c!='\t')visible=1;}
 return visible;
}
static int api(char*in,int len,char*out){
 if(len<9||in[6]!='\n'||memcmp(in,pin,6)){failures++;return 403;}
 char*r=in+7,*op=memchr(r,'\n',len-7);if(!op||op-r>40||op==r)return 400;
 *op++=0;char*end=in+len;
 if(end-op<3)return 400;
 if(op[0]=='K'||op[0]=='X'){
  if(strtoul(r,NULL,10)!=settings_revision)return 409;
  char*nl=memchr(op,'\n',end-op);if(!nl)return 400;int ol=(int)(nl-op);
  if(op[0]=='K'){
   if(ol<2||ol>3)return 400;int id=0;
   for(int i=1;i<ol;i++){if(op[i]<'0'||op[i]>'9')return 400;id=id*10+op[i]-'0';}
   int rc=v35_set_city(id);if(rc!=200)return rc;
  }else{
   if(ol!=2||(op[1]!='0'&&op[1]!='1'))return 400;
   int rc=v35_set_pure(op[1]-'0');if(rc!=200)return rc;
   if(op[1]=='1')pure_suppressed=0; /* explicit re-enable clears manual-return suppression */
  }
  settings_revision++;dirty=1;
 }else if(op[0]=='S'||op[0]=='W'||op[0]=='A'||op[0]=='M'||op[0]=='D'){
  /* V31 settings / work-time / important-date domain (unchanged). */
  if(strtoul(r,NULL,10)!=settings_revision)return 409;
  if(op[0]=='S'){
   if(end-op<5||op[1]<'0'||op[1]>'1'||op[2]<'0'||op[2]>'2'||op[3]<'0'||op[3]>'2'||op[4]!='\n')return 400;
   int nt=op[1]-'0',ns=op[2]-'0',nr=op[3]-'0',oldstyle=style,oldrate=rate,oldtheme=theme;
   style=ns;rate=nr;theme=nt;
   if(!store_prefs(style,done,rate,theme)){style=oldstyle;rate=oldrate;theme=oldtheme;return 507;}
   if(nt!=oldtheme)theme_apply();
   settings_revision++;dirty=1;
  }else if(op[0]=='W'){
   if(end-op<18||op[17]!='\n')return 400;
   int v[4];
   for(int k=0;k<4;k++){
    v[k]=0;for(int j=0;j<4;j++){char c=op[1+k*4+j];if(c<'0'||c>'9')return 400;v[k]=v[k]*10+c-'0';}
   }
   static KdPlan cand;cand=plan;
   cand.start=v[0];cand.end=v[1];cand.lunch_start=v[2];cand.lunch_end=v[3];
   if(!kd_valid_schedule(&cand))return 400;
   if(!kd_save_plan(&cand))return 507;
   plan=cand;settings_revision++;dirty=1;
  }else{
   char*nl=memchr(op,'\n',end-op);if(!nl||nl-op>4)return 400;
   *nl=0;char*payload=nl+1;
   static KdPlan cand;
   if(op[0]=='D'){
    int idx=-1;
    if(op[1]>='0'&&op[1]<='9'&&op[2]==0)idx=op[1]-'0';
    else if(op[1]>='0'&&op[1]<='9'&&op[2]>='0'&&op[2]<='9'&&op[3]==0)idx=(op[1]-'0')*10+op[2]-'0';
    else return 400;
    if(idx<0||idx>=plan.count)return 400;
    cand=plan;
    for(int j=idx;j+1<cand.count;j++)cand.events[j]=cand.events[j+1];
    memset(&cand.events[cand.count-1],0,sizeof(KdEvent));cand.count--;
   }else{
    int idx=-1;
    if(op[0]=='A'){
     if(op[1]!=0||plan.count>=KD31_EVENT_COUNT)return 400;
     idx=plan.count;
    }else{
     if(op[1]<'0'||op[1]>'9'||op[2]!=0)return 400;
     idx=op[1]-'0';if(idx>=plan.count)return 400;
    }
    if(end-payload<10+1+1+1+KD31_EVENT_BYTES)return 400;
    int day=kd_parse_date(payload,10);if(day<0)return 400;
    char*p=payload+10;if(*p!='\n')return 400;p++;
    char*sep=memchr(p,'\n',end-p);if(!sep)return 400;
    int tlen=(int)(sep-p);if(!kd_valid_title(p,tlen))return 400;
    if(end-(sep+1)!=KD31_EVENT_BYTES)return 400;
    cand=plan;KdEvent*ev=&cand.events[idx];memset(ev,0,sizeof *ev);
    ev->day=day;memcpy(ev->title,p,tlen);ev->title[tlen]=0;
    memcpy(ev->pixels,sep+1,KD31_EVENT_BYTES);
    if(op[0]=='A')cand.count++;
   }
   if(!kd_save_plan(&cand))return 507;
   plan=cand;settings_revision++;dirty=1;
  }
 }else if(op[0]!='R'){
  /* V32 notes domain: its own revision and atomic notes32.dat store. */
  if(strtoul(r,NULL,10)!=revision)return 409;
  if(end-op<5)return 400;
  static KdNotes cand;
  time_t now=note_now();
  if(op[0]=='O'){
   if(end-op!=5||op[3]!='\n'||op[4]!='\n'||op[1]<'0'||op[1]>'8'||op[2]<'0'||op[2]>'8')return 400;
   int status=move_note(op[1]-'0',op[2]-'0',now);if(status!=200)return status;
  }else if(op[0]=='T'||op[0]=='P'||op[0]=='Z'){
   if(op[1]<'0'||op[1]>'0'+KD32_MAX_NOTES-1||op[2]<'0'||op[2]>'1'||op[3]!='\n')return 400;
   int i=op[1]-'0',flag=op[2]-'0';
   if(i>=KD32_MAX_NOTES||!notes.note[i].title[0])return 400;
   if(op[0]=='Z'&&flag&&notes.note[i].done)return 400;
   cand=notes;
   if(op[0]=='T'){
    cand.note[i].done=flag;
    if(flag)cand.note[i].remind_at=0;
   }else if(op[0]=='P'){
    cand.note[i].pinned=flag;
   }else{
    cand.note[i].remind_at=flag?(int)(now+KD32_SNOOZE_SECONDS):0;
   }
   cand.note[i].updated_at=(int)now;cand.note[i].updated_by=1;
   if(!notes_save(&cand))return 507;
   notes=cand;notes_mirror_done();
  }else if(op[0]=='E'){
   if(op[1]<'0'||op[1]>'0'+KD32_MAX_NOTES-1||op[2]!='0'||op[3]!='\n')return 400;
   int i=op[1]-'0';
   char*s=op+4,*sep=memchr(s,'\n',end-s);
   if(!sep||sep-s>100||end-sep!=6721)return 400;
   int tlen=(int)(sep-s);*sep=0;
   if(tlen&&!note_title_ok(s,tlen))return 400;
   cand=notes;
   if(!tlen)note_clear(&cand.note[i]);
   else{
    KdNote*n=&cand.note[i];memset(n->title,0,sizeof n->title);memcpy(n->title,s,tlen);
    memcpy(n->pixels,sep+1,KD32_PIXEL_BYTES);n->bitmap_valid=1;n->done=0;
    n->updated_at=(int)now;n->updated_by=1;
   }
   if(!notes_save(&cand))return 507;
   notes=cand;notes_mirror_done();
  }else if(op[0]=='C'){
   if(op[1]!='\n'||end-op<2+1+1+KD32_PIXEL_BYTES)return 400;
   char*s=op+2,*sep=memchr(s,'\n',end-s);
   if(!sep||sep-s<1||sep-s>100||end-sep!=KD32_PIXEL_BYTES+1)return 400;
   int i=-1;for(int k=0;k<KD32_MAX_NOTES;k++)if(!notes.note[k].title[0]){i=k;break;}
   if(i<0)return 400;
   int tlen=(int)(sep-s);*sep=0;
   if(!note_title_ok(s,tlen))return 400;
   cand=notes;KdNote*n=&cand.note[i];note_clear(n);
   memcpy(n->title,s,tlen);memcpy(n->pixels,sep+1,KD32_PIXEL_BYTES);
   n->bitmap_valid=1;n->updated_at=(int)now;n->updated_by=1;
   if(!notes_save(&cand))return 507;
   notes=cand;notes_mirror_done();
  }else return 400;
  revision++;dirty=1;
 }
 int n=snprintf(out,API_OUT,"%u\n",revision);
 for(int i=0;i<5;i++)n+=snprintf(out+n,API_OUT-n,"%d%s\n",notes.note[i].done?1:0,notes.note[i].title);
 n+=snprintf(out+n,API_OUT-n,"S %u %d %d %d\n",settings_revision,theme,style,rate);
 n+=snprintf(out+n,API_OUT-n,"W %d %d %d %d\n",plan.start,plan.end,plan.lunch_start,plan.lunch_end);
 n+=snprintf(out+n,API_OUT-n,"V %d %d\n",city_id,pure_enabled);
 n+=snprintf(out+n,API_OUT-n,"F %d %d\n",focus_today_minutes(),focus_today_sessions());
 for(int i=0;i<plan.count;i++){
  char date[16];kd_format_date(plan.events[i].day,date,sizeof date);
  n+=snprintf(out+n,API_OUT-n,"D %d %s %s\n",i,date,plan.events[i].title);
 }
 time_t now=note_now();int order[KD32_MAX_NOTES],no=note_order(now,order);
 for(int k=0;k<no;k++){
  int i=order[k];KdNote*nt=&notes.note[i];
  n+=snprintf(out+n,API_OUT-n,"N %d %d %d %d %d %d %s\n",i,nt->done?1:0,nt->pinned?1:0,nt->remind_at,nt->updated_at,nt->updated_by,nt->title);
 }
 return 200;
}
