/*
 * V35 local QR encoder for the Kindle phone-management screen.
 * Fixed QR version 3, error-correction M (29x29 modules, 44 data codewords),
 * byte mode, mask 0.  The only payload passed by the UI is the current
 * LAN HTTP address; no pin or other secret is ever encoded.
 */
#define KD_QR_SIZE 29
#define KD_QR_MAX_BYTES 42
static unsigned char kd_qr[KD_QR_SIZE][KD_QR_SIZE];

static unsigned char kd_qr_mul(unsigned char x,unsigned char y){
 int z=0;
 for(int i=7;i>=0;i--){
  z=(z<<1)^((z>>7)?0x11D:0);
  if((y>>i)&1)z^=x;
 }
 return (unsigned char)(z&0xFF);
}
static void kd_qr_set(unsigned char mod[29][29],unsigned char fun[29][29],int x,int y,int dark){
 if(x<0||x>=KD_QR_SIZE||y<0||y>=KD_QR_SIZE)return;
 fun[y][x]=1;mod[y][x]=(unsigned char)(dark?1:0);
}
static int kd_qr_make(const char*text){
 int len=(int)strlen(text);if(len<1||len>KD_QR_MAX_BYTES)return 0;
 unsigned char dat[44];memset(dat,0,sizeof dat);
 int bitpos=0;
 /* mode 0100 (byte), 8-bit count (version 1..9), payload */
 for(int i=3;i>=0;i--){if((4>>i)&1)dat[bitpos>>3]|=(unsigned char)(1<<(7-(bitpos&7)));bitpos++;}
 for(int i=7;i>=0;i--){if((len>>i)&1)dat[bitpos>>3]|=(unsigned char)(1<<(7-(bitpos&7)));bitpos++;}
 for(int k=0;k<len;k++)for(int i=7;i>=0;i--){if((((unsigned char)text[k])>>i)&1)dat[bitpos>>3]|=(unsigned char)(1<<(7-(bitpos&7)));bitpos++;}
 /* terminator, byte alignment, alternating pad bytes */
 int room=44*8-bitpos;if(room>4)room=4;bitpos+=room;
 while(bitpos&7)bitpos++;
 int bp=bitpos>>3;unsigned char pad=0xEC;
 while(bp<44){dat[bp++]=pad;pad=(unsigned char)(pad==0xEC?0x11:0xEC);}
 /* Reed-Solomon generator for 26 ECC codewords (alpha=2, primitive 0x11D) */
 unsigned char gen[27]={0};gen[0]=1;int deg=0;unsigned char root=1;
 for(int i=0;i<26;i++){
  unsigned char next[27];memset(next,0,sizeof next);
  next[0]=gen[0];
   for(int j=1;j<=deg;j++)next[j]=(unsigned char)(gen[j]^kd_qr_mul(gen[j-1],root));
  next[deg+1]=kd_qr_mul(gen[deg],root);
  memcpy(gen,next,sizeof gen);deg++;root=kd_qr_mul(root,2);
 }
 unsigned char rem[26];memset(rem,0,sizeof rem);
 for(int i=0;i<44;i++){
  unsigned char factor=(unsigned char)(dat[i]^rem[0]);
  for(int j=0;j<25;j++)rem[j]=(unsigned char)(rem[j+1]^kd_qr_mul(gen[j+1],factor));
  rem[25]=kd_qr_mul(gen[26],factor);
 }
 unsigned char cw[70];memcpy(cw,dat,44);memcpy(cw+44,rem,26);
 unsigned char fun[29][29];memset(fun,0,sizeof fun);memset(kd_qr,0,sizeof kd_qr);
 /* three 7x7 finders plus separators */
 const int baseX[3]={0,KD_QR_SIZE-7,0},baseY[3]={0,0,KD_QR_SIZE-7};
 for(int b=0;b<3;b++)for(int dy=-1;dy<=7;dy++)for(int dx=-1;dx<=7;dx++){
  int x=baseX[b]+dx,y=baseY[b]+dy;
  if(x<0||x>=KD_QR_SIZE||y<0||y>=KD_QR_SIZE)continue;
  int dark=dx>=0&&dx<=6&&dy>=0&&dy<=6&&(dx==0||dx==6||dy==0||dy==6||(dx>=2&&dx<=4&&dy>=2&&dy<=4));
  kd_qr_set(kd_qr,fun,x,y,dark);
 }
 /* timing patterns between finders */
 for(int i=8;i<KD_QR_SIZE-8;i++){kd_qr_set(kd_qr,fun,i,6,i%2==0);kd_qr_set(kd_qr,fun,6,i,i%2==0);}
 /* version 3 has one alignment pattern at (22,22) */
 for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
  int dark=abs(dx)==2||abs(dy)==2||(dx==0&&dy==0);kd_qr_set(kd_qr,fun,22+dx,22+dy,dark);
 }
 /* format information: ECC M (00) + mask 0 => 0x5412, two copies */
 unsigned int fmt=0x5412u;
 for(int i=0;i<=5;i++)kd_qr_set(kd_qr,fun,8,i,(fmt>>i)&1);
 kd_qr_set(kd_qr,fun,8,7,(fmt>>6)&1);kd_qr_set(kd_qr,fun,8,8,(fmt>>7)&1);kd_qr_set(kd_qr,fun,7,8,(fmt>>8)&1);
 for(int i=9;i<15;i++)kd_qr_set(kd_qr,fun,14-i,8,(fmt>>i)&1);
 for(int i=0;i<8;i++)kd_qr_set(kd_qr,fun,KD_QR_SIZE-1-i,8,(fmt>>i)&1);
 for(int i=8;i<15;i++)kd_qr_set(kd_qr,fun,8,KD_QR_SIZE-15+i,(fmt>>i)&1);
 kd_qr_set(kd_qr,fun,8,KD_QR_SIZE-8,1);
 /* zig-zag data placement, mask 0 ((x+y)%2==0) */
 int bit=0;
 for(int right=KD_QR_SIZE-1;right>=1;right-=2){
  if(right==6)right=5;
  int upward=((right+1)&2)==0;
  for(int vert=0;vert<KD_QR_SIZE;vert++){
   int y=upward?KD_QR_SIZE-1-vert:vert;
   for(int j=0;j<2;j++){
    int x=right-j;if(fun[y][x])continue;
    int dark=0;
    if(bit<70*8)dark=(cw[bit>>3]>>(7-(bit&7)))&1;
    bit++;
    if(((x+y)&1)==0)dark^=1;
    kd_qr[y][x]=(unsigned char)dark;
   }
  }
 }
 return 1;
}
static int kd_qr_dark(int x,int y){return x>=0&&x<KD_QR_SIZE&&y>=0&&y<KD_QR_SIZE&&kd_qr[y][x];}
static int kd_qr_draw(const char*text,int ox,int oy,int scale){
 if(!kd_qr_make(text))return 0;
 U saved=gc;
 gc=gc_white;box(ox,oy,(KD_QR_SIZE+8)*scale,(KD_QR_SIZE+8)*scale);
 gc=gc_black;
 for(int y=0;y<KD_QR_SIZE;y++)for(int x=0;x<KD_QR_SIZE;x++)if(kd_qr[y][x])box(ox+(x+4)*scale,oy+(y+4)*scale,scale,scale);
 gc=saved;return 1;
}
