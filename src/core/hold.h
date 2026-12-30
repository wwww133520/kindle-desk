typedef struct {long long start; int raw,done;} Hold;
static int update(Hold *h,long long t,int event,int inside,int contact){
 if(h->done)return 1;
 if(event==1 && inside && !h->start){h->start=t;h->raw=0;}
 if(!h->start)return 0;
 if(contact==1)h->raw=1;
 if(!inside || (h->raw && contact!=1) || (!h->raw && event==2)){
   h->start=0;h->raw=0;return 0;
 }
 return h->done=t-h->start>=3000;
}
