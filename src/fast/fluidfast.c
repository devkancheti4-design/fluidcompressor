/* fluidfast.c - FluidFast: word transform + libbsc, every block self-contained so transform, sort and coding all run in parallel.
   fluidfast c|p IN OUT [block_MB_of_input=1000] [coder 1|2]   (p = plain libbsc, same harness, no transform)
   fluidfast d IN OUT                                            THREADS=n (default all cores)  */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#if defined(PURE_C_FAST)
#include "fastc.h"
#elif defined(PURE_C)
#include "purec.h"
#else
#include "libbsc/libbsc.h"
#endif
#include "fast_laws.h"
static const unsigned char CODESET[]={0,1,2,3,4,5,6,7,8,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,127,192,193,221,223,241,242,243,244,245,246,247,248,249,250,251,252,253,254,255,198,200,205,210,211,212,220,222,238,240};
#define NCODE ((int)sizeof CODESET)
#define F_CAP 0
#define F_ALL 1
#define F_ESC 2
#define N1 25
#define NP (NCODE-3-N1)
#define MAXW (N1+NP*256)
static int CLS[256];
typedef struct {uint32_t h; int off,len,cnt,code;} Ent;
static unsigned char *pool; static size_t npool;
static Ent *dsm; static uint32_t dmask;                       /* dictionary-only table, read-only after build */
static unsigned char LET[256],UPB[256],LOW[256],ESCB[256],ACT[256],UP[256];
static uint32_t hsh(const unsigned char*s,int n){uint32_t h=2166136261u;for(int i=0;i<n;i++)h=(h^s[i])*16777619u;return h;}
static int cmpc(const void*a,const void*b){const Ent*x=*(Ent*const*)a,*y=*(Ent*const*)b;long sx=(long)x->cnt*(x->len-1),sy=(long)y->cnt*(y->len-1);return sx<sy?1:sx>sy?-1:memcmp(pool+x->off,pool+y->off,x->len<y->len?x->len:y->len);}
static int cmpr(const void*a,const void*b){const Ent*x=*(Ent*const*)a,*y=*(Ent*const*)b;int i=x->len-1,j=y->len-1;while(i>=0&&j>=0){int c=pool[x->off+i]-pool[y->off+j];if(c)return c;i--;j--;}return x->len-y->len;}
static void tables(void){for(int i=0;i<256;i++)CLS[i]=-1;for(int i=0;i<NCODE;i++)CLS[CODESET[i]]=i;
  for(int c=0;c<256;c++){LET[c]=(unsigned char)L_ISLET(c);UPB[c]=(unsigned char)L_ISUP(c);LOW[c]=LET[c]?(unsigned char)L_TOLOW(c):(unsigned char)c;
    ESCB[c]=(unsigned char)L_ESC(CLS[c]+1);ACT[c]=(unsigned char)L_DACT(CLS[c]+1);UP[c]=LET[c]?(unsigned char)L_TOUP(c):(unsigned char)c;}}
static int shape_of(const unsigned char*s,int len,int up){return L_SHAPE(UPB[s[0]] | (up==1)<<1 | (up==len)<<2 | (up>0)<<3 | (len>1)<<4);}
/* dictionary from the first 1/8 of the input; returns dictionary text (words, '\n' after each) */
static size_t build_dict(const unsigned char*in,size_t n,unsigned char*dout){
  uint32_t tm=(1u<<20)-1; Ent*tab=calloc(tm+1,sizeof(Ent)); free(pool); pool=malloc(16<<20); npool=0; unsigned char w[64]; size_t ns=n/8;
  for(size_t i=0;i<ns;){ if(!LET[in[i]]){i++;continue;} size_t j=i;int up=0;while(j<ns&&LET[in[j]]){up+=UPB[in[j]];j++;} int len=(int)(j-i);
    if(len<=64&&shape_of(in+i,len,up)!=3&&npool<(15<<20)){for(int k=0;k<len;k++)w[k]=LOW[in[i+k]]; uint32_t h=hsh(w,len),x=h&tm;
      for(;;x=(x+1)&tm){Ent*e=&tab[x]; if(!e->len){e->h=h;e->len=len;e->off=(int)npool;memcpy(pool+npool,w,len);npool+=len;e->code=-1;e->cnt=1;break;}
        if(e->h==h&&e->len==len&&!memcmp(pool+e->off,w,len)){e->cnt++;break;}}}
    i=j;}
  int nw=0; Ent**L=malloc(sizeof(Ent*)*(tm+1)); for(uint32_t i=0;i<=tm;i++)if(tab[i].len>=2&&tab[i].cnt>=4)L[nw++]=&tab[i];
  qsort(L,nw,sizeof(Ent*),cmpc);
  int nd=0; Ent**D=malloc(sizeof(Ent*)*MAXW); for(int k=0;k<nw&&nd<MAXW;k++){int cl=nd<N1?1:2; if(L[k]->len<=cl)continue; D[nd++]=L[k];}
  qsort(D+N1,nd>N1?nd-N1:0,sizeof(Ent*),cmpr); for(int k=0;k<nd;k++)D[k]->code=k;
  int sb=1; while(sb<nd*4)sb<<=1; free(dsm); dsm=calloc(sb,sizeof(Ent)); dmask=sb-1;
  size_t o=0; for(int k=0;k<nd;k++){uint32_t x=D[k]->h&dmask;while(dsm[x].len)x=(x+1)&dmask;dsm[x]=*D[k]; memcpy(dout+o,pool+D[k]->off,D[k]->len);o+=D[k]->len;dout[o++]=10;}
  free(L);free(D);free(tab); return o;}
static size_t enc_chunk(const unsigned char*in,size_t n,unsigned char*out){
  unsigned char w[64]; size_t o=0; const unsigned char ESCC=CODESET[F_ESC];
  for(size_t i=0;i<n;){ unsigned char c=in[i];
    if(!LET[c]){ if(__builtin_expect(ESCB[c],0))out[o++]=ESCC; out[o++]=c; i++; continue; }
    size_t j=i; int up=0; uint32_t h=2166136261u;
    while(j<n&&LET[in[j]]){unsigned char ch=in[j]; up+=UPB[ch]; if(j-i<64){w[j-i]=LOW[ch]; h=(h^LOW[ch])*16777619u;} j++;}
    int len=(int)(j-i); Ent*e=0; int shape=3;
    if(len<=64){ shape=shape_of(in+i,len,up);
      if(shape!=3){uint32_t ix=h&dmask; for(;;ix=(ix+1)&dmask){Ent*q=&dsm[ix]; if(!q->len)break; if(q->h==h&&q->len==len&&!memcmp(pool+q->off,w,len)){e=q;break;}}}}
    if(shape==1)out[o++]=CODESET[F_CAP]; else if(shape==2)out[o++]=CODESET[F_ALL];
    if(e){int cd=e->code; if(L_ONEB(cd)) out[o++]=CODESET[3+cd]; else {int r=cd-N1; out[o++]=CODESET[3+N1+L_PFX(r)]; out[o++]=(unsigned char)L_SND(r);} }
    else { if(shape==3) memcpy(out+o,in+i,len); else memcpy(out+o,w,len); o+=len; }
    i=j; }
  return o;}
static unsigned char*W; static int ln[MAXW],off[MAXW+1],nd; static const unsigned char*dtext;
static void load_dict(const unsigned char*d,size_t hl){free((void*)dtext); free(W); dtext=d;nd=0;for(size_t p=0;p<hl;){off[nd]=(int)p;while(d[p]!=10)p++;ln[nd]=(int)(p-off[nd]);nd++;p++;}
  W=calloc((size_t)nd*64+64,1); for(int k=0;k<nd;k++)memcpy(W+(size_t)k*64,d+off[k],ln[k]<64?ln[k]:64);}
static size_t dec_chunk(const unsigned char*q,size_t n,unsigned char*out,size_t lim){
  size_t o=0; int cap=0; const unsigned char*e=q+n;
  while(q<e){ unsigned char c=*q++; int act=ACT[c];
    if(__builtin_expect(act==0&&!cap,1)){out[o++]=c;continue;}
    if(act==1){c=*q++;act=0;}
    if(act==2){cap=1;continue;} if(act==3){cap=2;continue;}
    if(act==0){ if(cap&&LET[c]){out[o++]=UP[c]; if(cap==1)cap=0; continue;} cap=0; out[o++]=c; continue;}
    int k=CLS[c]; int cd= act==4 ? k-3 : N1+((k-3-N1)<<8)+*q++;
    int L=ln[cd]; if(__builtin_expect(L<=32&&o+32<=lim,1))memcpy(out+o,W+(size_t)cd*64,32); else memcpy(out+o,dtext+off[cd],L);
    if(cap==2){for(int t=0;t<L;t++)out[o+t]=UP[out[o+t]];} else if(cap==1)out[o]=UP[out[o]];
    o+=L; cap=0; }
  return o;}
/* jobs: one per block */
typedef struct {const unsigned char*src; size_t sl; unsigned char*mid,*dst; size_t ml; int zl; unsigned char*out; size_t ol;} Job;
static Job*JB; static int NJ,CODER,PLAIN,DEC; static volatile int NEXT;
static void*worker(void*a){(void)a; for(;;){int i=__sync_fetch_and_add(&NEXT,1); if(i>=NJ)return 0; Job*j=&JB[i];
  if(!DEC){ const unsigned char*m=j->src; size_t ml=j->sl; if(!PLAIN){j->mid=malloc(j->sl*2+64); ml=enc_chunk(j->src,j->sl,j->mid); m=j->mid;}
    j->ml=ml; j->dst=malloc(ml+LIBBSC_HEADER_SIZE+4096);
    j->zl=bsc_compress(m,j->dst,(int)ml,LIBBSC_DEFAULT_LZPHASHSIZE,LIBBSC_DEFAULT_LZPMINLEN,LIBBSC_BLOCKSORTER_BWT,CODER,LIBBSC_FEATURE_FASTMODE);
    if(j->mid){free(j->mid);j->mid=0;} }
  else { int bs,ds; bsc_block_info(j->src,LIBBSC_HEADER_SIZE,&bs,&ds,LIBBSC_FEATURE_FASTMODE);
    if(PLAIN){bsc_decompress(j->src,bs,j->out,ds,LIBBSC_FEATURE_FASTMODE);}
    else{unsigned char*m=malloc((size_t)ds+64); bsc_decompress(j->src,bs,m,ds,LIBBSC_FEATURE_FASTMODE); dec_chunk(m,(size_t)ds,j->out,j->ol); free(m);} } }}
static void run(int nt){NEXT=0;pthread_t th[64];if(nt>64)nt=64;if(nt>NJ)nt=NJ;for(int i=0;i<nt;i++)pthread_create(&th[i],0,worker,0);for(int i=0;i<nt;i++)pthread_join(th[i],0);}
/* ---- in-memory API (used by fluidlog too) ---- */
static size_t ff_bound(size_t n){return n+n/2+(8<<20);}
static size_t ff_pack(const unsigned char*in,size_t n,unsigned char*out,size_t B,int coder,int plain,int nt){
  CODER=coder; PLAIN=plain; DEC=0; uint32_t dl=0; unsigned char*dict=malloc(4<<20);
  if(!PLAIN){ unsigned char*dt=malloc(4<<20); size_t d=build_dict(in,n,dt); dl=(uint32_t)bsc_compress(dt,dict,(int)d,LIBBSC_DEFAULT_LZPHASHSIZE,LIBBSC_DEFAULT_LZPMINLEN,LIBBSC_BLOCKSORTER_BWT,2,LIBBSC_FEATURE_FASTMODE); free(dt);}
  JB=calloc(n/B+2+n/((size_t)1<<20),sizeof(Job)); NJ=0; size_t p=0;
  while(p<n){size_t e=p+B; if(e>=n)e=n; else { if(!PLAIN) while(e<n&&LET[in[e-1]])e++; } JB[NJ].src=in+p; JB[NJ].sl=e-p; NJ++; p=e;}
  run(nt);
  uint64_t n64=n; uint32_t nj=NJ; size_t o=0; memcpy(out,&n64,8); memcpy(out+8,&nj,4); out[12]=(unsigned char)PLAIN; out[13]=out[14]=out[15]=0; o=16;
  memcpy(out+o,&dl,4); o+=4; memcpy(out+o,dict,dl); o+=dl;
  for(int i=0;i<NJ;i++){uint64_t sl=JB[i].sl; memcpy(out+o,&sl,8); o+=8; memcpy(out+o,JB[i].dst,JB[i].zl); o+=JB[i].zl; free(JB[i].dst);}
  free(JB); free(dict); return o;}

/* ---- reentrant plain path (no dictionary, no globals): many chunks can pack/unpack at once ---- */
typedef struct { Job*jb; int nj, coder, dec; volatile int next; } PCtx;
static void*pworker(void*a){ PCtx*c=a; for(;;){ int i=__sync_fetch_and_add(&c->next,1); if(i>=c->nj) return 0; Job*j=&c->jb[i];
  if(!c->dec){ j->dst=malloc(j->sl+LIBBSC_HEADER_SIZE+4096);
    j->zl=bsc_compress(j->src,j->dst,(int)j->sl,LIBBSC_DEFAULT_LZPHASHSIZE,LIBBSC_DEFAULT_LZPMINLEN,LIBBSC_BLOCKSORTER_BWT,c->coder,LIBBSC_FEATURE_FASTMODE); }
  else { int bs,ds; bsc_block_info(j->src,LIBBSC_HEADER_SIZE,&bs,&ds,LIBBSC_FEATURE_FASTMODE); bsc_decompress(j->src,bs,j->out,ds,LIBBSC_FEATURE_FASTMODE); } } }
static void prun(PCtx*c,int nt){ c->next=0; pthread_t th[64]; if(nt>64)nt=64; if(nt>c->nj)nt=c->nj; if(nt<1)nt=1;
  for(int i=0;i<nt;i++) pthread_create(&th[i],0,pworker,c); for(int i=0;i<nt;i++) pthread_join(th[i],0); }
static size_t ff_pack_plain(const unsigned char*in,size_t n,unsigned char*out,size_t B,int coder,int nt){
  PCtx c={0}; c.coder=coder; c.jb=calloc(n/B+2,sizeof(Job)); size_t p=0;
  while(p<n){ size_t e=p+B; if(e>n)e=n; c.jb[c.nj].src=in+p; c.jb[c.nj].sl=e-p; c.nj++; p=e; }
  prun(&c,nt); uint64_t n64=n; uint32_t nj=c.nj, dl=0; memcpy(out,&n64,8); memcpy(out+8,&nj,4); out[12]=1; out[13]=out[14]=out[15]=0; size_t o=16;
  memcpy(out+o,&dl,4); o+=4;
  for(int i=0;i<c.nj;i++){ uint64_t sl=c.jb[i].sl; memcpy(out+o,&sl,8); o+=8; memcpy(out+o,c.jb[i].dst,c.jb[i].zl); o+=c.jb[i].zl; free(c.jb[i].dst); }
  free(c.jb); return o; }
static size_t ff_unpack_plain(const unsigned char*in,unsigned char*out,int nt){
  uint64_t n64; uint32_t nj,dl; memcpy(&n64,in,8); memcpy(&nj,in+8,4); memcpy(&dl,in+16,4);
  PCtx c={0}; c.dec=1; c.nj=(int)nj; c.jb=calloc(c.nj?c.nj:1,sizeof(Job)); size_t p=20+dl,o=0;
  for(int i=0;i<c.nj;i++){ uint64_t sl; memcpy(&sl,in+p,8); p+=8; int bs,ds; bsc_block_info(in+p,LIBBSC_HEADER_SIZE,&bs,&ds,LIBBSC_FEATURE_FASTMODE);
    c.jb[i].src=in+p; c.jb[i].out=out+o; o+=sl; p+=bs; }
  prun(&c,nt); free(c.jb); return (size_t)n64; }
static size_t ff_orig(const unsigned char*in){uint64_t n64; memcpy(&n64,in,8); return (size_t)n64;}
static size_t ff_unpack(const unsigned char*in,size_t n,unsigned char*out,int nt){ (void)n;
  uint64_t n64; uint32_t nj,dl; memcpy(&n64,in,8); memcpy(&nj,in+8,4); PLAIN=in[12]; DEC=1; memcpy(&dl,in+16,4);
  if(!PLAIN){int bs,ds; bsc_block_info(in+20,LIBBSC_HEADER_SIZE,&bs,&ds,LIBBSC_FEATURE_FASTMODE); unsigned char*dt=malloc(ds+64); bsc_decompress(in+20,bs,dt,ds,LIBBSC_FEATURE_FASTMODE); load_dict(dt,ds);}
  size_t p=20+dl,o=0; NJ=(int)nj; JB=calloc(NJ,sizeof(Job));
  for(int i=0;i<NJ;i++){uint64_t sl; memcpy(&sl,in+p,8); p+=8; int bs,ds; bsc_block_info(in+p,LIBBSC_HEADER_SIZE,&bs,&ds,LIBBSC_FEATURE_FASTMODE);
    JB[i].src=in+p; JB[i].out=out+o; JB[i].ol=sl; o+=sl; p+=bs;}
  run(nt); free(JB); DEC=0; return (size_t)n64;}
static int ff_ready;
static void ff_init(void){ if(!ff_ready){ tables(); bsc_init(LIBBSC_FEATURE_FASTMODE); ff_ready=1; } }
#ifndef FF_NO_MAIN
int main(int argc,char**argv){
  if(argc<4){fprintf(stderr,"fluidfast c|p|d IN OUT [block_MB] [coder]\n");return 1;}
  ff_init();
  int NT=getenv("THREADS")?atoi(getenv("THREADS")):(int)sysconf(_SC_NPROCESSORS_ONLN);
  FILE*f=fopen(argv[2],"rb");fseek(f,0,SEEK_END);size_t n=ftell(f);fseek(f,0,SEEK_SET);unsigned char*in=malloc(n+64);if(fread(in,1,n,f)!=n)return 1;fclose(f);
  FILE*g=fopen(argv[3],"wb");
  if(argv[1][0]=='t'){ unsigned char*dt=malloc(4<<20); uint32_t d=(uint32_t)build_dict(in,n,dt); unsigned char*o=malloc(n*2+64); size_t m=enc_chunk(in,n,o);
    uint64_t n64=n; fwrite(&n64,8,1,g); fwrite(&d,4,1,g); fwrite(dt,1,d,g); fwrite(o,1,m,g); fclose(g); return 0; }
  if(argv[1][0]=='u'){ uint64_t n64; uint32_t d; memcpy(&n64,in,8); memcpy(&d,in+8,4); load_dict(in+12,d); unsigned char*o=malloc(n64+128);
    dec_chunk(in+12+d,n-12-d,o,n64+128); fwrite(o,1,n64,g); fclose(g); return 0; }
  if(argv[1][0]!='d'){ size_t B=(size_t)(argc>4?atoi(argv[4]):1000)<<20; unsigned char*o=malloc(ff_bound(n));
    size_t z=ff_pack(in,n,o,B,argc>5?atoi(argv[5]):1,argv[1][0]=='p',NT); fwrite(o,1,z,g); fclose(g); fprintf(stderr,"in %zu out %zu blocks %d\n",n,z,NJ); }
  else { unsigned char*o=malloc(ff_orig(in)+128); size_t on=ff_unpack(in,n,o,NT); fwrite(o,1,on,g); fclose(g); }
  return 0;}
#endif
