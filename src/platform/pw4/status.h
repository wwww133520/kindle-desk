#include <dirent.h>
static int read_cell(const char*root,const char*name,int known){
 char p[640],line[80],extra;int v;
 snprintf(p,sizeof p,"%s/%s/type",root,name);
 FILE*f=fopen(p,"r");
 if(f){int ok=fscanf(f,"%79s",line)==1&&!strcmp(line,"Battery");fclose(f);if(!ok&&!known)return 0;}
 else if(!known)return 0;
 snprintf(p,sizeof p,"%s/%s/capacity",root,name);f=fopen(p,"r");if(!f)return 0;
 int valid=fscanf(f,"%d %c",&v,&extra)==1&&v>=0&&v<=100;fclose(f);
 if(!valid)return 0;
 battery=v;
 snprintf(p,sizeof p,"%s/%s/charging",root,name);f=fopen(p,"r");
 if(f){if(fscanf(f,"%d",&v)==1&&(v==0||v==1))charging=v;fclose(f);}
 if(charging<0){
  snprintf(p,sizeof p,"%s/%s/status",root,name);f=fopen(p,"r");
  if(f){if(fgets(line,sizeof line,f)){
   line[strcspn(line,"\r\n")]=0;
   if(!strcmp(line,"Charging"))charging=1;
   else if(!strcmp(line,"Discharging")||!strcmp(line,"Full")||!strcmp(line,"Not charging"))charging=0;
  }fclose(f);}
 }
 return 1;
}
static void find_cell(const char*root){
 battery=charging=-1;
 const char*names[]={"bd71827_bat","bd7181x_bat","battery","max77696-battery","bq27541","BAT0","max77796-battery","bq27xxx-battery"};
 for(unsigned i=0;i<sizeof names/sizeof *names;i++)if(read_cell(root,names[i],1))return;
 DIR*d=opendir(root);if(!d)return;
 struct dirent*e;while((e=readdir(d)))if(e->d_name[0]!='.'&&read_cell(root,e->d_name,0))break;
 closedir(d);
}
#ifndef _WIN32
static void read_status(void){
 find_cell("/sys/class/power_supply");
 signal_db=-999;char line[200];
 FILE*f=fopen("/proc/net/wireless","r");
 if(f){while(fgets(line,sizeof line,f)){
  float db;if(sscanf(line," wlan0: %*x %*f %f",&db)==1&&db<0&&db>=-120)signal_db=(int)db;
 }fclose(f);}
}
#endif
