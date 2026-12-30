static void symbol(int x,int y,int c){
 if(c<=2){
 int cx=c?x-10:x,cy=c?y-10:y;
 for(int a=0;a<360;a+=3){
 double v=a*.01745329252;
 for(int r=10;r<15;r++)box(cx+(int)(r*cos(v)),cy+(int)(r*sin(v)),2,2);
 }
 for(int a=0;a<8;a++)for(int r=20;r<=26;r++)box(cx+(int)(r*cos(a*.785398)),cy+(int)(r*sin(a*.785398)),3,3);
 if(!c)return;
 }
 int b=y+(c<=3?13:2);
 for(int i=-26;i<=26;i++){
 int h=(int)sqrt(144-(abs(i)-14)*(abs(i)-14)>0?144-(abs(i)-14)*(abs(i)-14):0)+11;
 if(abs(i)<=17){int z=16+(int)sqrt(289-i*i);if(z>h)h=z;}
 box(x+i,b-h,1,h);
 }
 if(c==45||c==48){box(x-22,b+6,44,4);box(x-17,b+15,34,4);}
 else if(c>48){
 for(int k=-1;k<=1;k++){
 if((c>=71&&c<=77)||c==85||c==86){box(x+16*k-5,b+13,11,3);box(x+16*k-1,b+9,3,11);}
 else for(int j=0;j<13;j++)box(x+16*k+3-j/2,b+7+j,4,1);
 }}
}
