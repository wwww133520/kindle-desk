/* Logical monochrome canvas. Diff runs are sent in native rotated X coordinates. */
static unsigned char frames[2][1072][1448];
static int front,collect,initialized;
/* X CopyArea: publish final pixels only, never show the white/black intermediate passes. */
static int copies,area_sent;
static void copy_region(int x,int y,int w,int h){
 if(w<=0||h<=0||x<0||y<0||x+w>1072||y+h>1448)return;
 U xy=(U)x|((U)y<<16);
 U a[]={62|(7<<16),backing,win,gc_black,xy,xy,(U)w|((U)h<<16)};
 SEND(a);copies++;area_sent+=w*h;
#ifdef TEST_COPY
 test_copy(x,y,w,h);
#endif
}
static void present(int full){
 unsigned char (*cur)[1448]=frames[front^1],(*old)[1448]=frames[front];
 collect=0;
 copies=area_sent=0;
 typedef struct{int l,t,r,b;} Bounds;
 Bounds damage[6][6]={0};
 if(full||!initialized){
  if(backing){gc=theme?gc_black:gc_white;batch[count++]=(Rect){0,0,1072,1448};flush();}
  else cleararea(0,0,1448,1072);
  full=1;
 }
 for(int c=0;c<2;c++){
  if(full&&c==theme)continue;
  gc=c?gc_black:gc_white;
  for(int y=0;y<1072;y++){
   if(!full&&!memcmp(cur[y],old[y],1448))continue;
   for(int x=0;x<1448;){
    if(cur[y][x]!=c||(!full&&old[y][x]==c)){x++;continue;}
    int start=x++;
    while(x<1448&&cur[y][x]==c&&(full||old[y][x]!=c))x++;
    if(!full&&backing){
     for(int p=start;p<x;){
      int end=(p/256+1)*256;if(end>x)end=x;
     Bounds*d=&damage[y/192][p/256];
     if(!d->r){d->l=p;d->t=y;d->b=y+1;}
     else{if(p<d->l)d->l=p;if(y<d->t)d->t=y;if(y+1>d->b)d->b=y+1;}
     if(end>d->r)d->r=end;p=end;
     }
    }
    batch[count++]=(Rect){1071-y,start,1,x-start};if(count==500)flush();
   }
  }
  flush();
 }
 if(backing){
  if(full)copy_region(0,0,1072,1448);
  else for(int i=0;i<6;i++)for(int j=0;j<6;j++){
   Bounds*d=&damage[i][j];if(d->r)copy_region(1072-d->b,d->l,d->b-d->t,d->r-d->l);
  }
 }
 front^=1;initialized=1;gc=theme?gc_white:gc_black;
}
