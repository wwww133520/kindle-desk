static int cups=0,goal=8,interval=60,order[]={0,1,2},visible_rows=7;
static long water_day;
static long long move_due;
static int move_alert,save_error;
static const int tops[]={135,546,596},heights[]={411,50,329};
static void wellness_save(void){
 FILE*f=fopen("daily.tmp","w");
 save_error=1;
 if(!f)return;
 int ok=fprintf(f,"%ld %d %d %d %d %d %d %d\n",water_day,cups,goal,interval,visible_rows,order[0],order[1],order[2])>0;
 if(fclose(f)||!ok)return;
#ifdef _WIN32
 __declspec(dllimport) int __stdcall MoveFileExA(const char*,const char*,unsigned long);
 if(MoveFileExA("daily.tmp","daily.dat",9))save_error=0;
#else
 if(!rename("daily.tmp","daily.dat"))save_error=0;
#endif
}
static void wellness_load(long day,long long ms){
 FILE*f=fopen("daily.dat","r");
 long d;int c,g,v,r,a,b,h;
 if(f){
 if(fscanf(f,"%ld%d%d%d%d%d%d%d",&d,&c,&g,&v,&r,&a,&b,&h)==8&&c>=0&&c<=99&&g>0&&g<=20&&v>=0&&v<=180&&r>0&&r<=7&&a>=0&&a<3&&b>=0&&b<3&&h>=0&&h<3&&a!=b&&a!=h&&b!=h){
 cups=d==day?c:0;goal=g;interval=v;visible_rows=r;order[0]=a;order[1]=b;order[2]=h;}
 fclose(f);}
 water_day=day;move_due=ms+interval*60000LL;
}
static void wellness_tick(long day,long long ms){
 if(day!=water_day){water_day=day;cups=0;wellness_save();dirty=1;}
 if(interval&&!move_alert&&ms>=move_due){move_alert=dirty=1;}
}
static void wellness_page(void){
 wchar_t b[64];
 swprintf(b,64,L"今日喝水   %d / %d 杯",cups,goal);text(724,220,58,b);
 frame(180,291,1088,20);if(cups)box(184,295,1080*(cups>goal?goal:cups)/goal,12);
 const wchar_t*actions[]={L"撤销",L"喝一杯",L"目标 -",L"目标 +"};
 for(int i=0;i<4;i++){int x=256+312*i;frame(x-128,360,256,92);text(x,406,36,actions[i]);}
 box(85,506,1278,2);
 if(interval)swprintf(b,64,L"久坐提醒   %d 分钟",interval);
 else wcscpy(b,L"久坐提醒已关闭");
 text(724,580,36,move_alert?L"请起身活动一下":b);
 const wchar_t*controls[]={L"- 5",L"+ 5",L"已活动",L"推迟10分钟",L"开关"};
 for(int i=0;i<5;i++){int x=204+i*260;frame(x-115,665,230,94);text(x,712,36,controls[i]);}
 text(724,837,36,save_error?L"保存失败":L"每杯 250 毫升");
}
static void wellness_tap(int x,int y){
 if(y>=345&&y<=465&&x>=100&&x<1348){
 int k=(x-100)/312;
 if(k==0&&cups)cups--;
 if(k==1&&cups<99)cups++;
 if(k==2&&goal>1)goal--;
 if(k==3&&goal<20)goal++;
 }else if(y>=650&&y<=780&&x>=74&&x<1374){
 int k=(x-74)/260;
 if(k==4)interval=interval?0:60;
 else if(!interval)return;
 if(k==0&&interval>5)interval-=5;
 if(k==1&&interval<180)interval+=5;
 move_due=focus_now+(k==3?10:interval)*60000LL;move_alert=0;
 }else return;
 wellness_save();
}
static void layout_page(void){
 const wchar_t*names[]={L"时钟与天气",L"日期与工作进度",L"手机便签"};
 if(save_error)text(724,212,36,L"保存失败");else text(724,212,46,L"首页布局");
 for(int i=0;i<3;i++){
 int y=354+i*145,k=order[i];
 text(305,y,36,names[k]);text(725,y,36,visible_rows&(1<<k)?L"显示":L"隐藏");
 if(i)text(995,y,36,L"上移");
 if(i<2)text(1240,y,36,L"下移");
 box(112,y+65,1224,2);}
 text(365,825,36,L"恢复默认");text(1090,825,36,L"返回设置");
}
static void layout_tap(int x,int y){
 if(y>750){if(x>724){page=5;return;}visible_rows=7;for(int i=0;i<3;i++)order[i]=i;}
 else if(y>=282&&y<717){
 int i=(y-282)/145,k=order[i];
 if(x<850){if(visible_rows!=(1<<k))visible_rows^=1<<k;}
 else{int j=i+(x<1120?-1:1);if(j>=0&&j<3){order[i]=order[j];order[j]=k;}}
 }else return;
 wellness_save();
}
static int home_y(int y){
 int top=135;
 for(int i=0;i<3;i++){
 int k=order[i];if(!(visible_rows&(1<<k)))continue;
 if(y<top+heights[k])return y-top+tops[k];
 top+=heights[k];}
 return -1;
}
static void home_draw(struct tm d,time_t t,time_t utc,int offline){
 int top=135;
 for(int i=0;i<3;i++){
 int k=order[i];if(!(visible_rows&(1<<k)))continue;
 y_offset=top-tops[k];
 if(k==0){face(d);box(928,150,2,380);weather(offline);}
 if(k==1){home_date_lunar(&d,t/86400);kd_home_status(t/86400,d.tm_hour*60+d.tm_min);}
 if(k==2)home_notes(utc);
 top+=heights[k];}
 y_offset=0;
}
