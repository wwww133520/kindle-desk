/*
 * Core view state for the device header. PW4 hardware probing lives in
 * src/platform/pw4/status.h and only updates these values; the renderer keeps
 * ownership of the drawing and of the unavailable/unknown sentinel values.
 */
static int battery=-1,charging=-1,signal_db=-999,hold_seconds;
static long long hint_until;
static void header_controls(void){
 wchar_t b[32];
 if(signal_db!=-999){
  int bars=1+(signal_db>=-80)+(signal_db>=-70)+(signal_db>=-60);
  for(int i=0;i<bars;i++)box(925+10*i,85-8*(i+1),6,8*(i+1));
 }
 if(battery>=0){
  swprintf(b,32,L"%d%%",battery);text(1026,71,28,b);
  if(charging==1){box(1082,68,18,4);box(1089,61,4,18);}
 }
 if(hold_seconds){swprintf(b,32,L"%d 秒",hold_seconds);text(1265,71,28,b);return;}
 if(hint_until){text(1265,71,28,L"长按 3 秒退出");return;}
 box(1193,51,4,40);box(1193,51,22,4);box(1193,87,22,4);box(1205,69,32,4);
 for(int i=0;i<12;i++){box(1236-i,69-i,4,4);box(1236-i,69+i,4,4);}
 text(1290,71,28,L"退出");
}
