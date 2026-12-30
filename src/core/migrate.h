/*
 * V36 starts with an independent data directory (desk36).
 *
 * On its first run it copies only missing data files from the sibling V35.1
 * directory (../desk35), or from ../desk342 when V35 was never installed.
 * The source directory is opened read-only and is never renamed or written.
 * Existing files in desk36 always win.  Executables, scripts, logs, markers
 * and temporary files are deliberately not in the inheritance allow-list.
 */
static int kd_copy_regular(const char*src,const char*dst){
 FILE*in=fopen(src,"rb");if(!in)return 0;
 FILE*out=fopen("migrate.copy","wb");
 if(!out){fclose(in);return 0;}
 unsigned char b[4096];size_t n;int ok=1;
 while((n=fread(b,1,sizeof b,in))>0)if(fwrite(b,1,n,out)!=n){ok=0;break;}
 if(ferror(in))ok=0;
 if(ok&&fflush(out))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(out)))ok=0;
#endif
 fclose(in);
 if(fclose(out)||!ok){remove("migrate.copy");return 0;}
 if(rename("migrate.copy",dst)){remove("migrate.copy");return 0;}
 return 1;
}
static int kd_path_exists(const char*p){struct stat st;return stat(p,&st)==0;}
static int kd_inherit_file(const char*dir,const char*name){
 char src[160],dst[80];
 snprintf(src,sizeof src,"%s/%s",dir,name);
 snprintf(dst,sizeof dst,"%s",name);
 if(!kd_path_exists(src)||kd_path_exists(dst))return 1;
 return kd_copy_regular(src,dst);
}
static int kd_v36_marker(void){
 FILE*f=fopen(".v36.tmp","wb");if(!f)return 0;
 int ok=fputs("Kindle Desk V36 data inherited read-only from desk35 (or desk342)\n",f)>=0;
 if(ok&&fflush(f))ok=0;
#ifndef _WIN32
 if(ok&&fsync(fileno(f)))ok=0;
#endif
 if(fclose(f)||!ok){remove(".v36.tmp");return 0;}
 if(rename(".v36.tmp",".v36-initialized")){remove(".v36.tmp");return 0;}
 return 1;
}
static void kd_migrate_v36(void){
 if(kd_path_exists(".v36-initialized"))return;
 const char*src=NULL;
 if(kd_path_exists("../desk35"))src="../desk35";
 else if(kd_path_exists("../desk342"))src="../desk342";
 if(!src)return;
 static const char*names[]={"daily.dat","prefs","notes32.dat","desk31.dat","xuzhou.json",
  "note0.bin","note1.bin","note2.bin","note3.bin","note4.bin","note.tmp","txn",
  "place35.dat","focus35.dat"};
 for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++)
  if(!kd_inherit_file(src,names[i]))return;
 for(int i=1;i<KD_CITY_COUNT;i++){
  char name[32];snprintf(name,sizeof name,"weather_%d.json",i);
  if(!kd_inherit_file(src,name))return;
 }
 kd_v36_marker();
}
