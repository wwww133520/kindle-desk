/* Mainland China 2026-2027. Verify shifts before extending this table.
 https://www.beijing.gov.cn/cs/gncs/zcwj/202603/t20260327_4568275.html
 https://www.hubei.gov.cn/zfwj/ezbd/202611/t20261111_6083134.shtml
 */
static int holiday(long day){
 struct tm d=dt(day);int key=(d.tm_year+1900)*10000+(d.tm_mon+1)*100+d.tm_mday;
 const int off[]={20260101,20260215,20260404,20260501,20260619,20260925,20261001,20270101,20270205,20270403,20270501,20270609,20270915,20271001};
 const int len[]={3,9,3,5,3,3,7,3,9,3,5,1,1,7};
 const int shifts[]={20260104,20260214,20260228,20260509,20260920,20261010,20270131,20270214,20270508,20270926,20271009};
 for(unsigned i=0;i<sizeof shifts/sizeof *shifts;i++)if(key==shifts[i])return -1;
 for(int i=0;i<14;i++)if(key>=off[i]&&key<off[i]+len[i])return i%7+1;
 return 0;
}
static const wchar_t*fest[]={L"",L"元旦",L"春节",L"清明节",L"劳动节",L"端午节",L"中秋节",L"国庆节"};
static void countdown(long today){
 wchar_t b[48];int h=holiday(today);
 if(h>0)swprintf(b,48,L"%ls假期",fest[h]);
 else if(h<0)swprintf(b,48,L"今天补班");
 else{
 int n=1;while(n<=130&&(h=holiday(today+n))<=0)n++;
 if(n>130)return;
 swprintf(b,48,L"距%ls假期还有 %d 天",fest[h],n);}
 text(724,71,28,b);
}
static void calendar(long today){
 struct tm d=dt(selected);wchar_t b[48];swprintf(b,48,L"%d年%d月",1900+d.tm_year,d.tm_mon+1);
 text(724,198,46,b);text(173,198,36,L"上个月");text(1275,198,36,L"下个月");text(1000,198,36,L"今天");
 for(int i=0;i<7;i++){b[0]=L"一二三四五六日"[i];b[1]=0;text(154+i*190,275,36,b);}
 long base=start(selected);
 for(int i=0;i<42;i++){
 long day=base+i;struct tm a=dt(day);if(a.tm_mon!=d.tm_mon)continue;
 int x=154+i%7*190,y=365+i/7*79,h=holiday(day);
 if(day==selected)frame(x-85,y-38,170,76);
 if(day==today)box(x-67,y-17,10,10);
 num(x,y-17,a.tm_mday);
 if(h)text(x+57,y-16,28,h<0?L"班":L"休");
 int v=lunar[day-20089],m=v/32,k=v%32;
 if(k==1)swprintf(b,48,L"%ls%lc月",m>16?L"闰":L"",L" 正二三四五六七八九十冬腊"[m%16]);
 else swprintf(b,48,L"%lc%lc",k<=10?L'初':k<=19?L'十':k==20?L'二':k<30?L'廿':L'三',L"十一二三四五六七八九"[k%10]);
 text(x,y+17,28,b);
 }
 datepart(&d,selected,1);
 int h=holiday(selected);
 if(h>0)swprintf(b,48,L"%ls假期",fest[h]);
 else if(h<0)swprintf(b,48,L"补班");
 else if(d.tm_year!=126&&d.tm_year!=127)swprintf(b,48,L"未录入调休");
 else b[0]=0;
 text(1180,850,36,b);
 if(selected==today)swprintf(b,48,L"今天");
 else swprintf(b,48,L"%ld 天%lc",labs(selected-today),selected>today?L'后':L'前');
 text(221,850,36,b);
}
