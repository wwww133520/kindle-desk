#include "hold.h"
#include <sys/ioctl.h>
static int touch=-1;
static int contact(void){
 unsigned char keys[96]={0};
 if(touch<0)return -1;
 if(ioctl(touch,0x80604518UL,keys)>=0){}
 else return -1;
 if(keys[330/8]&(1<<(330%8)))return 1;
 int slots[2]={57,-1};
 if(ioctl(touch,0x8008450aUL,slots)>=0 && slots[1]>=0)return 1;
 return 0;
}
