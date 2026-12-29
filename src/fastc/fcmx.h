/* fcmx.h -- pure-C context-mixing coder for FluidFast (-DPURE_C_FAST, tag 'Z' sections).
   Model per bit: a zero-shot bit predictor (bit-count state -> probability, bp_laws.h) in every context slot of orders 0-4 and 6, two column contexts (byte above in the previous line), a match model,
   a logistic mixer and one APM stage, then a binary arithmetic coder. Every per-bit decision is a law
   from cmx_laws.h (counter updates, match-length cap, error gain, clamps, newline test).
   Input is cut into independent blocks coded on threads.
   Format: [u32 n][u32 nb] then nb x [u32 zlen] then the block streams. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include "cmx_laws.h"
#include "bp_laws.h"
#define CNI 9
#ifndef CMX_BLOCK
#define CMX_BLOCK (1u << 20)
#endif
static int16_t CST[4096]; static uint16_t CSQ[4096]; static pthread_once_t cmx_once = PTHREAD_ONCE_INIT;
/* supplied material: the logistic tables (squash = 4096/(1+e^-x), stretch = its inverse), 8.8 fixed point */
static void cmx_tabs(void){ bp_init(); for(int i=0;i<4096;i++){ double x=(i-2048)/256.0; int v=(int)(4096/(1+exp(-x))); CSQ[i]=(uint16_t)(v>4095?4095:v<1?1:v); }
  for(int p=0;p<4096;p++){ double q=(p+0.5)/4096; int v=(int)lround(log(q/(1-q))*256); CST[p]=(int16_t)(v>2047?2047:v<-2047?-2047:v); } }
static inline int cmx_squash(int d){ return CSQ[L_SQCLAMP(d)+2048]; }
typedef struct { uint32_t x1,x2,x; uint8_t*p,*e; } CAC;
typedef struct { int hb; uint8_t *T[CNI-1]; int W[256][CNI]; uint16_t A2[1024][33]; int32_t *MT; uint16_t MC[64][2]; } CMX;
static CMX *cmx_new(int n){ CMX *X=calloc(1,sizeof(CMX)); X->hb=12; while(X->hb<22 && (1<<X->hb)<n*2) X->hb++;
  for(int i=0;i<CNI-1;i++){ X->T[i]=calloc(1u<<X->hb,1); }
  for(int i=0;i<256;i++) for(int j=0;j<CNI;j++) X->W[i][j]=1<<14;
  for(int i=0;i<1024;i++) for(int j=0;j<33;j++) X->A2[i][j]=(uint16_t)(cmx_squash((j-16)*128)*16);
  X->MT=malloc(sizeof(int32_t)<<20); memset(X->MT,-1,sizeof(int32_t)<<20);
  for(int q=0;q<64;q++) X->MC[q][0]=X->MC[q][1]=32768; return X; }
static void cmx_free(CMX *X){ for(int i=0;i<CNI-1;i++) free(X->T[i]); free(X->MT); free(X); }
/* one block: dec=0 codes in[0..n) into out, returns bytes; dec=1 decodes inl bytes of in into out[0..n) */
static int cmx_run(const uint8_t*in,uint8_t*out,int n,int dec,size_t inl){
  CMX *X=cmx_new(n); const int HB=X->hb;
  CAC c={0,0xffffffffu,0,out,out+(dec?0:2*(size_t)n+64)}; if(dec){c.p=(uint8_t*)in; c.e=(uint8_t*)in+inl; for(int k=0;k<4;k++)c.x=(c.x<<8)|(c.p<c.e?*c.p++:0);}
  uint32_t h[CNI]; uint64_t hist=0; const uint8_t*D=dec?out:in; int col=0,lsp=0,psp=0,mp=-1,ml=0;
  for(int i=0;i<n;i++){
    int s=dec?0:in[i], node=1;
    { int ab=(i>=1&&psp+col<lsp)?D[psp+col]:0, ab2=(psp+col+1<lsp)?D[psp+col+1]:0;
      h[6]=((uint32_t)(ab|(col<<8))*0x2545F491u)>>8; h[7]=((uint32_t)(ab|(ab2<<8)|((hist&0xff)<<16))*0x9E3779B9u)>>8; }
    h[0]=0; h[1]=(hist&0xff)<<8; h[2]=((hist&0xffff)*0x9E3779B1u)>>8; h[3]=((hist&0xffffff)*0x85EBCA77u)>>8;
    h[4]=((hist&0xffffffffull)*0xC2B2AE3Du)>>8; h[5]=((hist&0xffffffffffffull)*0x27D4EB2Full)>>20;
    int mb=(ml>0)?D[mp]:-1; uint32_t base[CNI]; int nn=1;
    for(int k=7;k>=0;k--){
      if(k==7||k==3){ uint32_t salt=(k==3)?(uint32_t)node*0x9E3779B1u:0x1234567u; nn=1;
        for(int j=0;j<CNI-1;j++) base[j]=((((h[j]+(uint32_t)j*0x51ED27u)^salt)*0x2545F491u)>>(32-HB))&~15u; }
      int st[CNI], mexp=-1, mci=0, dot=0; uint32_t ix[CNI];
      if(mb>=0 && ((mb+256)>>(k+1))==node){ mexp=(mb>>k)&1; mci=L_MCAP(ml); }
      for(int j=0;j<CNI-1;j++){ ix[j]=base[j]+nn; st[j]=CST[BP_PT[X->T[j][ix[j]]]]; dot+=st[j]*X->W[node][j]; }
      if(mexp>=0){ int pmm=X->MC[mci][mexp]>>4; st[8]=mexp?CST[pmm]:-CST[pmm]; } else st[8]=0;
      dot+=st[8]*X->W[node][8];
      int pm=cmx_squash(dot>>16);
      int sv=CST[pm]+2048, lo=sv>>7, wt=sv&127; uint16_t*ap=X->A2[((hist&0xff)*4+(k>5?k-5:0))&1023];
      int pa=(ap[lo]*(128-wt)+ap[lo+1]*wt)>>11, p=L_PCLAMP((pm+3*pa)>>2);
      uint32_t m=c.x1+(uint32_t)(((uint64_t)(c.x2-c.x1)*(uint32_t)p)>>12); int bit;
      if(dec) bit=c.x<=m; else bit=(s>>k)&1;
      if(bit)c.x2=m; else c.x1=m+1;
      while(((c.x1^c.x2)&0xff000000u)==0){ if(dec){c.x1<<=8;c.x2=(c.x2<<8)|255;c.x=(c.x<<8)|(c.p<c.e?*c.p++:0);} else {*c.p++=(uint8_t)(c.x2>>24);c.x1<<=8;c.x2=(c.x2<<8)|255;} }
      int err=L_GAIN((bit<<12)-pm);
      if(mexp>=0){ uint16_t*t=&X->MC[mci][mexp]; *t=(uint16_t)(bit==mexp?L_MUP(*t):L_MDN(*t)); }
      for(int j=0;j<CNI;j++){ X->W[node][j]+=(st[j]*err+0x8000)>>16; if(j==CNI-1)continue; uint8_t*t=&X->T[j][ix[j]]; *t=bit?BP_U1T[*t]:BP_U0T[*t]; }
      int tg=bit?65535:0; ap[lo]+=(tg-ap[lo])*(128-wt)>>13; ap[lo+1]+=(tg-ap[lo+1])*wt>>13;
      node=node*2+bit; nn=nn*2+bit; }
    s=node&255; if(dec) out[i]=(uint8_t)s; hist=(hist<<8)|(uint64_t)s;
    if(ml>0 && D[mp]==s){ ml++; mp++; } else ml=0;
    if(L_ISNL(s)){ psp=lsp; lsp=i+1; col=0; } else col++;
    if(i>=5){ uint32_t hh=(uint32_t)(((hist&0xffffffffffffull)*0x9E3779B97F4A7C15ull)>>44); if(ml==0 && X->MT[hh]>=0){ mp=X->MT[hh]; ml=1; } X->MT[hh]=i+1; } }
  int r=n; if(!dec){ for(int k=0;k<4;k++){*c.p++=(uint8_t)(c.x2>>24);c.x2<<=8;} r=(int)(c.p-out); }
  cmx_free(X); return r; }
typedef struct { const uint8_t*in; uint8_t*out; int n, dec; size_t inl, r; } CMXJ;
static void *cmx_job(void *a){ CMXJ*j=a; j->r=(size_t)cmx_run(j->in,j->out,j->n,j->dec,j->inl); return 0; }
static void cmx_all(CMXJ*J,int nb){ pthread_t t[12]; int k=0;
  while(k<nb){ int m=nb-k<12?nb-k:12; for(int i=0;i<m;i++) pthread_create(&t[i],0,cmx_job,&J[k+i]); for(int i=0;i<m;i++) pthread_join(t[i],0); k+=m; } }
static size_t cmx_pack(const unsigned char*in,size_t n,unsigned char**out){ pthread_once(&cmx_once,cmx_tabs);
  int nb=n?(int)((n+CMX_BLOCK-1)/CMX_BLOCK):0; CMXJ*J=calloc((size_t)nb+1,sizeof(CMXJ));
  for(int b=0;b<nb;b++){ size_t o=(size_t)b*CMX_BLOCK, l=n-o<CMX_BLOCK?n-o:CMX_BLOCK; J[b]=(CMXJ){in+o,malloc(2*l+64),(int)l,0,0,0}; }
  cmx_all(J,nb); size_t t=8+4*(size_t)nb; for(int b=0;b<nb;b++) t+=J[b].r;
  *out=malloc(t+8); uint32_t a=(uint32_t)n,c=(uint32_t)nb; memcpy(*out,&a,4); memcpy(*out+4,&c,4); size_t q=8+4*(size_t)nb;
  for(int b=0;b<nb;b++){ uint32_t z=(uint32_t)J[b].r; memcpy(*out+8+4*b,&z,4); memcpy(*out+q,J[b].out,J[b].r); q+=J[b].r; free(J[b].out); }
  free(J); return t; }
static size_t cmx_unpack(const unsigned char*z,size_t L,unsigned char*out){ pthread_once(&cmx_once,cmx_tabs); (void)L;
  uint32_t n,nb; memcpy(&n,z,4); memcpy(&nb,z+4,4); CMXJ*J=calloc((size_t)nb+1,sizeof(CMXJ)); size_t q=8+4*(size_t)nb;
  for(uint32_t b=0;b<nb;b++){ uint32_t zl; memcpy(&zl,z+8+4*b,4); size_t o=(size_t)b*CMX_BLOCK, l=n-o<CMX_BLOCK?n-o:CMX_BLOCK;
    J[b]=(CMXJ){z+q,out+o,(int)l,1,zl,0}; q+=zl; }
  cmx_all(J,(int)nb); free(J); return n; }
