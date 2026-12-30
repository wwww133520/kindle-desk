static int hourly;
static int values(char*p,const char*k,int*a,int lo,int hi){
 p=strstr(p,k);if(!p)return 0;p+=strlen(k);
 for(int i=0;i<168;i++){
 char*end;double v=strtod(p,&end);
 if(end==p||!isfinite(v)||v<lo||v>hi||*end!=(i==167?']':','))return 0;
 a[i]=(int)round(v);p=end+1;
 }
 return 1;
}
static int hours(char*s,struct tm*d,int draw){
 char*p=strstr(s,"\"hourly\":{");if(!p)return 0;
 int temp[168],code[168],rain[168];
 if(!values(p,"\"temperature_2m\":[",temp,-90,70)||!values(p,"\"weather_code\":[",code,0,99)||!values(p,"\"precipitation_probability\":[",rain,0,100))return 0;
 char*q=strstr(p,"\"time\":[");if(!q)return 0;q+=8;
 char key[40];strftime(key,sizeof key,"\"%Y-%m-%dT%H:00\"",d);
 int idx=-1;
 for(int i=0;i<168;i++){
 if(strncmp(q,key,18)==0)idx=i;
 if(*q!='"'||!strchr(q,'"'))return 0;
 char*end=strchr(q+1,'"');if(!end||end-q!=17||end[1]!=(i==167?']':','))return 0;
 if(i<167)q=end+2;
 }
 if(idx<0||idx>161)return 0;
 if(!draw)return 1;
 text(183,292,28,L"时间");text(412,292,28,L"天气");text(612,292,28,L"气温");text(801,292,28,L"降水概率");
 for(int i=0;i<7;i++){
 int j=idx+i,y=363+78*i,h=d->tm_hour+i;wchar_t b[40];
 swprintf(b,40,L"%ls%02d:00",h>=24?L"明天 ":L"",h%24);text(183,y,36,b);
 text(412,y,46,sky(code[j]));swprintf(b,40,L"%d°C",temp[j]);text(612,y,36,b);
 swprintf(b,40,L"%d%%",rain[j]);text(801,y,36,b);
 }
 return 1;
}
static int valid_forecast(const char*path){
 char s[16384];FILE*f=fopen(path,"rb");if(!f)return 0;
 int n=fread(s,1,sizeof s-1,f);fclose(f);s[n]=0;
 time_t t=time(NULL)+KD_REGION_TZ_OFFSET_SECONDS;struct tm d=*gmtime(&t);int v[7];
 char*p=strstr(s,"\"daily\":{");
 return p&&series(p,"\"temperature_2m_min\":[",v)&&series(p,"\"temperature_2m_max\":[",v)&&series(p,"\"weather_code\":[",v)&&hours(s,&d,0);
}
