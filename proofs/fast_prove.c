#include <stdio.h>
#include "../src/fast/fast_laws.h"
#define P(x) ewt_plain_##x
static int pislet(int c){return (((c|32)-97u)<26u);} static int pisup(int c){return ((c-65u)<26u);}
static int pshape(int x){ if(!(x&8))return 0; if((x&1)&&(x&2))return 1; if((x&4)&&(x&16))return 2; return 3; }
static int pdact(int k){ return k==0?0:k==1?2:k==2?3:k==3?1:k<=28?4:5; }
int main(void){ long bad=0,n=0;
 for(int c=0;c<256;c++){n+=2;bad+=L_ISLET(c)!=pislet(c);bad+=L_ISUP(c)!=pisup(c); if(pislet(c)){n+=2;bad+=L_TOLOW(c)!=(c|32);bad+=L_TOUP(c)!=(c&~32);}}
 for(int k=0;k<=60;k++){n+=2;bad+=L_ESC(k)!=(k!=0);bad+=L_DACT(k)!=pdact(k);}
 for(int x=0;x<32;x++){n++;bad+=L_SHAPE(x)!=pshape(x);}
 for(int c=0;c<25+32*256;c++){n++;bad+=L_ONEB(c)!=(c<25);} for(int r=0;r<32*256;r++){n+=2;bad+=L_PFX(r)!=(r>>8);bad+=L_SND(r)!=(r&255);}
 printf("laws checked on every domain row: %ld, wrong: %ld %s\n",n,bad,bad?"FAIL":"PROVEN");return bad!=0;}
