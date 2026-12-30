/* V35 city selection + pure-clock preference.  Small atomic config file only;
 * weather caches themselves are one file per city id (see weather_path). */
#include "cities.h"
typedef struct { char magic[8]; uint32_t version, city, pure, checksum; } V35ConfigDisk;
static int city_id=KD_REGION_DEFAULT_CITY;
static int pure_enabled=0;
static int pure_suppressed=0; /* manual-return suppression (session only) */
static unsigned city_generation=0;
static uint32_t v35_fnv(const void*v,size_t n){
 const unsigned char*s=v;uint32_t h=2166136261u;
 while(n--){h^=*s++;h*=16777619u;}
 return h;
}
static const wchar_t*city_name(int id){return kd_cities[(id>=0&&id<KD_CITY_COUNT)?id:KD_REGION_DEFAULT_CITY].name;}
static const wchar_t*city_region(int id){return kd_cities[(id>=0&&id<KD_CITY_COUNT)?id:KD_REGION_DEFAULT_CITY].region;}
static void weather_cache_path(int id,char*out,int n){
 if(id==0)snprintf(out,(size_t)n,"xuzhou.json");
 else snprintf(out,(size_t)n,"weather_%d.json",id);
}
static void weather_tmp_path(int id,char*out,int n){
 if(id==0)snprintf(out,(size_t)n,"xuzhou.tmp");
 else snprintf(out,(size_t)n,"weather_%d.tmp",id);
}
static void v35_load(void){
 city_id=KD_REGION_DEFAULT_CITY;pure_enabled=0;city_generation=0;
 FILE*f=fopen("place35.dat","rb");if(!f)return;
 V35ConfigDisk d;int ok=fread(&d,sizeof d,1,f)==1;fclose(f);
 if(!ok||memcmp(d.magic,"KD35PLAC",8)||d.version!=1||d.city>=KD_CITY_COUNT||d.pure>1)return;
 if(d.checksum!=v35_fnv(&d,sizeof(d)-sizeof(d.checksum)))return;
 city_id=(int)d.city;pure_enabled=(int)d.pure;
}
static int v35_save_with(int city,int pure){
 V35ConfigDisk d;memset(&d,0,sizeof d);memcpy(d.magic,"KD35PLAC",8);d.version=1;d.city=(uint32_t)city;d.pure=(uint32_t)pure;
 d.checksum=v35_fnv(&d,sizeof(d)-sizeof(d.checksum));
 FILE*f=fopen("place35.tmp","wb");if(!f)return 0;
 int ok=fwrite(&d,sizeof d,1,f)==1;
 if(ok&&fflush(f))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(f)))ok=0;
#endif
 if(fclose(f)||!ok){remove("place35.tmp");return 0;}
 if(rename("place35.tmp","place35.dat")){remove("place35.tmp");return 0;}
 return 1;
}
static int v35_set_city(int id){
 if(id<0||id>=KD_CITY_COUNT)return 400;
 if(!v35_save_with(id,pure_enabled))return 507;
 city_id=id;city_generation++;request=1;dirty=1;return 200;
}
static int v35_set_pure(int on){
 if(on!=0&&on!=1)return 400;
 if(!v35_save_with(city_id,on))return 507;
 pure_enabled=on;dirty=1;return 200;
}
