static void flip_card_dark(int x,int value,int top){
 const Glyph *digits[2]={NULL,NULL};
 for(unsigned i=0;i<sizeof glyphs/sizeof *glyphs;i++){
  const Glyph*g=&glyphs[i];if(g->size!=260)continue;
  if(g->code=='0'+value/10)digits[0]=g;
  if(g->code=='0'+value%10)digits[1]=g;
 }
 if(!digits[0]||!digits[1])return;
 /* White rounded outline over the black window, then black card interior. */
 flush();gc=gc_white;
 for(int y=0;y<370;y++){
  int dy=24-(y<185?y:369-y);
  int edge=dy>0?24-(int)sqrt(576-dy*dy):0;
  box(x-187+edge,top+y,374-2*edge,1);
 }
 flush();gc=gc_black;
 for(int y=4;y<366;y++){
  int dy=24-(y<185?y:369-y);
  int edge=dy>0?24-(int)sqrt(576-dy*dy):0;
  int a=edge+4,b=374-edge-4;
  if(b>a)box(x-187+a,top+y,b-a,1);
 }
 for(int y=183;y<187;y++)box(x-187,top+y,374,1);
 flush();gc=gc_white;
 int left=187-(digits[0]->width+digits[1]->width)/2;
 for(int k=0;k<2;k++){
  const Glyph*g=digits[k];
  for(int j=0;j<g->n;j++){
   Rect r=ink[g->offset+j];int row=167+(int16_t)r.y,col=left+(int16_t)r.x;
   if(row>=0&&row<370&&col>=0&&col+r.w<=374)box(x-187+col,top+row,r.w,r.h);
  }
  left+=g->width;
 }
}
static void flip_card(int x,int value,int top){
 if(theme){flip_card_dark(x,value,top);return;}
 // Leave digit pixels white in the cleared panel. Only paint black runs.
 static unsigned char white[370][374];
 memset(white,0,sizeof white);
 const Glyph *digits[2]={NULL,NULL};
 for(unsigned i=0;i<sizeof glyphs/sizeof *glyphs;i++){
 const Glyph*g=&glyphs[i];if(g->size!=260)continue;
 if(g->code=='0'+value/10)digits[0]=g;
 if(g->code=='0'+value%10)digits[1]=g;
 }
 if(!digits[0]||!digits[1])return;
 int left=187-(digits[0]->width+digits[1]->width)/2;
 for(int k=0;k<2;k++){
 const Glyph*g=digits[k];
 for(int j=0;j<g->n;j++){
  Rect r=ink[g->offset+j];int row=167+(int16_t)r.y,col=left+(int16_t)r.x;
  if(row>=0&&row<370&&col>=0&&col+r.w<=374)memset(white[row]+col,1,r.w);
 }
 left+=g->width;
 }
 for(int y=0;y<370;y++){
 int dy=24-(y<185?y:369-y);
 int edge=dy>0?24-(int)sqrt(576-dy*dy):0;
 if(y>=183&&y<187)continue;
 int end=374-edge;
 for(int a=edge;a<end;){
  while(a<end&&white[y][a])a++;
  int b=a;while(a<end&&!white[y][a])a++;
  if(a>b)box(x-187+b,top+y,a-b,1);
 }
 }
}
