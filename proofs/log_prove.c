#include <stdio.h>
#include "../src/fast/log_laws.h"
int main(void){ unsigned long long bad=0,n=0;
 for(int c=0;c<256;c++){n++;bad+=L_ISDIG(c)!=(c>='0'&&c<='9');}
 for(int x=0;x<4;x++){n+=2;bad+=L_ROUTE(x)!=((x&1)?0:(x&2)?1:2);bad+=L_FIELD(x)!=((x&1)?0:(x&2)?1:2);}
 uint32_t u=0; do{ uint32_t o=(u>>31)?(u^0xFFFFFFFFu):(u^0x80000000u); n+=2; bad+=L_ORD32(u)!=o; bad+=L_UNORD32(o)!=u; u++; } while(u);
 printf("log laws checked on every domain row: %llu, wrong: %llu %s\n",n,bad,bad?"FAIL":"PROVEN"); return bad!=0; }
