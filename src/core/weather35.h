/* V35 weather fetch helpers shared by extra.h and the offline tests. */
static int offline=1;
static void weather_url(int fc,char*url,int n){
 if(fc<0||fc>=KD_CITY_COUNT)fc=KD_REGION_DEFAULT_CITY;
 snprintf(url,(size_t)n,"https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f&current=temperature_2m,weather_code,wind_speed_10m,wind_direction_10m&hourly=temperature_2m,weather_code,precipitation_probability&daily=temperature_2m_min,temperature_2m_max,weather_code&timezone=%s&forecast_days=7",kd_cities[fc].lat,kd_cities[fc].lon,KD_REGION_WEATHER_TZ_ENC);
}
/* Commit a finished fetch.  A result from an older city or older generation
 * is removed and can never become any city's cache. */
static int weather_finish(int fc,unsigned fg,int child_ok){
 char tmp[40],cache[40];weather_tmp_path(fc,tmp,sizeof tmp);weather_cache_path(fc,cache,sizeof cache);
 if(fg!=city_generation||fc!=city_id){remove(tmp);printf("weather discard stale city=%d current=%d\n",fc,city_id);return 0;}
 Weather w;int valid=child_ok&&readwx(tmp,&w)&&valid_forecast(tmp);
 if(valid&&rename(tmp,cache))valid=0;
 if(!valid)remove(tmp);
 offline=!valid;printf("weather city=%d offline=%d\n",fc,offline);return 1;
}
