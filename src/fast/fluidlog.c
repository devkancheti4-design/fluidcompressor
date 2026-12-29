/* fluidlog.c - FluidFast for logs and AI transcripts. Three modes, picked by the ROUTE law from the first 64 KB:
   JSON  (JSON lines): the float law - every number whose exact text is Python's repr of a float32 value becomes a
         marker in the text and 4 bytes (ORD32 order) in a per-field stream; text -> word transform + libbsc.
   LOG   (log lines): the FIELD law - the first 10 space-separated fields of each line go to their own column, each coded
         against the same field on the line before (same / numeric delta / literal); each stream -> zstd or libbsc,
         whichever is smaller.
   TEXT: word transform + libbsc.
   fluidlog c IN OUT | fluidlog d IN OUT        THREADS=n.  Every decision is a law in fast_laws.h / log_laws.h. */
#define FF_NO_MAIN
#include "fluidfast.c"
#include "log_laws.h"
#include "hive.h"
#include "inflight_law.h"
#include "pyrepr.h"
#if !defined(PURE_C) && !defined(PURE_C_FAST)
#include <zstd.h>
#endif
#include <math.h>
static int NTH;
typedef struct { unsigned char*b; size_t n,cap; } Buf;
static void bput(Buf*x,const void*p,size_t k){ if(x->n+k>x->cap){x->cap=(x->n+k)*2+4096;x->b=realloc(x->b,x->cap);} memcpy(x->b+x->n,p,k); x->n+=k; }
static void bput1(Buf*x,unsigned char c){ bput(x,&c,1); }
static unsigned char DIG[256];
/* ---- sections: each stream stored by whichever back end is smaller ---- */
#if defined(PURE_C_FAST)   /* tag Z (was zstd) -> pure-C context-mixing coder */
#include "fcmx.h"
/* sections are context-mixed in parallel up front; zpack then takes the ready result */
#define ZQ 16
static const unsigned char*zq_in[ZQ]; static size_t zq_n[ZQ],zq_len[ZQ]; static unsigned char*zq_out[ZQ]; static int zq_k;
typedef struct { int i; } ZQJ;
static void *zq_job(void*a){ int i=((ZQJ*)a)->i; zq_len[i]=cmx_pack(zq_in[i],zq_n[i],&zq_out[i]); return 0; }
static size_t zq_m(size_t n,const unsigned char*in){ size_t m = n>((size_t)16<<20) ? ((size_t)8<<20) : n;
  if(m<n){ const unsigned char*e=in+m; while(m<n && *e!='\n'){m++;e++;} } return m; }
static void zprep(int k,const unsigned char**in,const size_t*n){ pthread_t t[ZQ]; ZQJ a[ZQ]; zq_k=k<ZQ?k:ZQ;
  for(int i=0;i<zq_k;i++){ zq_in[i]=in[i]; zq_n[i]=zq_m(n[i],in[i]); zq_out[i]=0; a[i].i=i; pthread_create(&t[i],0,zq_job,&a[i]); }
  for(int i=0;i<zq_k;i++) pthread_join(t[i],0); }
/* decode side: walk k section headers, context-mixed ones are decoded in parallel up front */
static const unsigned char*zd_z[ZQ]; static size_t zd_L[ZQ],zd_N[ZQ]; static unsigned char*zd_out[ZQ]; static int zd_k;
static void *zd_job(void*a){ int i=((ZQJ*)a)->i; zd_out[i]=malloc(zd_N[i]+128); cmx_unpack(zd_z[i],zd_L[i],zd_out[i]); return 0; }
static void zdprep(const unsigned char*p,int k){ pthread_t t[ZQ]; ZQJ a[ZQ]; zd_k=0;
  for(int i=0;i<k&&i<ZQ;i++){ unsigned char tag=*p; uint64_t N,L; memcpy(&N,p+1,8); memcpy(&L,p+9,8);
    if(tag=='Z'){ int j=zd_k++; zd_z[j]=p+17; zd_L[j]=L; zd_N[j]=N; a[j].i=j; pthread_create(&t[j],0,zd_job,&a[j]); } p+=17+L; }
  for(int j=0;j<zd_k;j++) pthread_join(t[j],0); }
static unsigned char*zd_take(const unsigned char*z){ for(int j=0;j<zd_k;j++) if(zd_z[j]==z&&zd_out[j]){ unsigned char*o=zd_out[j]; zd_out[j]=0; return o; } return 0; }
static size_t zpack(const unsigned char*in,size_t n,unsigned char**out){
  for(int i=0;i<zq_k;i++) if(zq_out[i] && zq_in[i]==in && zq_n[i]==n){ *out=zq_out[i]; zq_out[i]=0; return zq_len[i]; }
  return cmx_pack(in,n,out); }
#elif defined(PURE_C)   /* tag Z (was zstd) -> the same pure-C codec */
static size_t zpack(const unsigned char*in,size_t n,unsigned char**out){ *out=malloc(n+n/2+64); return (size_t)bsc_compress(in,*out,(int)n,0,0,0,0,0); }
#else
static size_t zpack(const unsigned char*in,size_t n,unsigned char**out){
  ZSTD_CCtx*c=ZSTD_createCCtx(); ZSTD_CCtx_setParameter(c,ZSTD_c_compressionLevel,getenv("ZLV")?atoi(getenv("ZLV")):17); ZSTD_CCtx_setParameter(c,ZSTD_c_windowLog,27);
  ZSTD_CCtx_setParameter(c,ZSTD_c_enableLongDistanceMatching,1); ZSTD_CCtx_setParameter(c,ZSTD_c_nbWorkers,NTH);
  size_t cap=ZSTD_compressBound(n); *out=malloc(cap); size_t z=ZSTD_compress2(c,*out,cap,in,n); ZSTD_freeCCtx(c); return z; }
/* back end per stream: on streams over 16 MB the candidates race on the first 8 MB, and only the winner runs in full */
#endif
static int CODR=2; static pthread_mutex_t FFM=PTHREAD_MUTEX_INITIALIZER;   /* the word-transform + bsc stage keeps global tables: one chunk at a time */
static size_t pack_with(int tag,const unsigned char*in,size_t n,unsigned char**z){
  if(tag=='Z') return zpack(in,n,z);
  *z=malloc(ff_bound(n)); if(tag=='B') return ff_pack_plain(in,n,*z,(size_t)(getenv("BLK_MB")?atoi(getenv("BLK_MB")):1000)<<20,CODR,NTH); pthread_mutex_lock(&FFM); size_t r=ff_pack(in,n,*z,(size_t)(getenv("WBLK_MB")?atoi(getenv("WBLK_MB")):128)<<20,CODR,tag=='B',NTH); pthread_mutex_unlock(&FFM); return r; }
static void put_section(Buf*o,const unsigned char*in,size_t n,int allow_words){
  const int cand[3]={'Z','B','W'}; int nc=allow_words?3:2; int tag='Z';
  size_t m = n>((size_t)16<<20) ? ((size_t)8<<20) : n;
  if(m<n){ const unsigned char*e=in+m; while(m<n && *e!='\n'){m++;e++;} }
  size_t best=(size_t)-1; unsigned char*bz=0;
  for(int i=0;i<nc;i++){ unsigned char*z; size_t l=pack_with(cand[i],in,m,&z); if(l<best){best=l;tag=cand[i];free(bz);bz=z;} else free(z); }
  if(m<n){ free(bz); best=pack_with(tag,in,n,&bz); }
  if(getenv("SECDBG")) fprintf(stderr,"sec %c %zu -> %zu\n",tag,n,best);
  uint64_t L=best,N=n; bput1(o,(unsigned char)tag); bput(o,&N,8); bput(o,&L,8); bput(o,bz,best); free(bz); }
static unsigned char* get_section(const unsigned char**p,size_t*n){
  unsigned char tag=**p; uint64_t N,L; memcpy(&N,*p+1,8); memcpy(&L,*p+9,8); const unsigned char*z=*p+17; *p=z+L; *n=N;
#if defined(PURE_C_FAST)
  unsigned char*out=tag=='Z'?zd_take(z):0; int ready=out!=0; if(!out) out=malloc(N+128);
  if(tag=='Z'){ if(!ready) cmx_unpack(z,L,out); }
#elif defined(PURE_C)
  unsigned char*out=malloc(N+128);
  if(tag=='Z'){ int bs,ds; bsc_block_info(z,LIBBSC_HEADER_SIZE,&bs,&ds,0); bsc_decompress(z,bs,out,ds,0); }
#else
  unsigned char*out=malloc(N+128);
  if(tag=='Z'){ ZSTD_DCtx*d=ZSTD_createDCtx(); ZSTD_DCtx_setParameter(d,ZSTD_d_windowLogMax,27); ZSTD_decompressDCtx(d,out,N,z,L); ZSTD_freeDCtx(d); }
#endif
  else if(z[12]==1) ff_unpack_plain(z,out,NTH);
  else { pthread_mutex_lock(&FFM); ff_unpack(z,L,out,NTH); pthread_mutex_unlock(&FFM); }
  return out; }
/* ---- ROUTE: facts from the first 64 KB ---- */
static int route_of(const unsigned char*in,size_t n){
  size_t m=n<65536?n:65536; int lines=0,brace=0,logl=0; size_t dig=0;
  for(size_t i=0;i<m;){ size_t j=i; int sp=0; while(j<m&&in[j]!='\n'){ sp+=in[j]==' '; dig+=DIG[in[j]]; j++; }
    if(j>i){ lines++; brace+=in[i]=='{'; logl+=sp>=4; } i=j+1; }
  int jsonl = lines>0 && brace*10>=lines*9, loglike = lines>0 && logl*10>=lines*8 && dig*10>=m;
  return L_ROUTE(jsonl | loglike<<1); }
typedef struct { const unsigned char*p; unsigned char*out; size_t n; } SJ;
static void*sj_run(void*a){ SJ*j=a; const unsigned char*q=j->p; j->out=get_section(&q,&j->n); return 0; }
/* ---- LOG mode: the FIELD law ---- */
#define KF 9
static int alldig(const unsigned char*s,size_t k){ if(!k) return 0; for(size_t i=0;i<k;i++) if(!DIG[s[i]]) return 0; return 1; }
static void log_enc(const unsigned char*in,size_t n,Buf*o){
  Buf cnt={0},col[KF+1]; memset(col,0,sizeof col); const unsigned char*pv[KF+1]; size_t pl[KF+1]; for(int i=0;i<=KF;i++){pv[i]=(const unsigned char*)"";pl[i]=0;}
  char num[32];
  for(size_t i=0;i<n;){ size_t e=i; while(e<n&&in[e]!='\n')e++;
    int parts=0; size_t s=i;
    while(1){ size_t t=s; if(parts<KF) while(t<e&&in[t]!=' ')t++; else t=e;
      const unsigned char*v=in+s; size_t vl=t-s; int f=parts;
      int eq = vl==pl[f] && !memcmp(v,pv[f],vl), numw = vl==pl[f] && vl<=18 && alldig(v,vl) && alldig(pv[f],pl[f]);
      int act=L_FIELD(eq | numw<<1);
      if(act==0) bput1(&col[f],1);
      else if(act==1){ long long d=atoll((const char*)v)-atoll((const char*)pv[f]); (void)0;
        char tmp[20]; memcpy(tmp,v,vl); tmp[vl]=0; char tp[20]; memcpy(tp,pv[f],pl[f]); tp[pl[f]]=0; d=atoll(tmp)-atoll(tp);
        int k=snprintf(num,sizeof num,"%lld",d); bput1(&col[f],2); bput(&col[f],num,k); }
      else { if(vl&&v[0]>=1&&v[0]<=3) bput1(&col[f],3); bput(&col[f],v,vl); }
      bput1(&col[f],'\n'); pv[f]=v; pl[f]=vl; parts++;
      if(t>=e) break; s=t+1; }
    bput1(&cnt,(unsigned char)parts); i=e+1; }
  unsigned char endnl = n && in[n-1]=='\n'; bput1(o,endnl);
#if defined(PURE_C_FAST)
  { const unsigned char*zi[KF+2]; size_t zn[KF+2]; zi[0]=cnt.b?cnt.b:(unsigned char*)""; zn[0]=cnt.n; for(int f=0;f<=KF;f++){ zi[f+1]=col[f].b?col[f].b:(unsigned char*)""; zn[f+1]=col[f].n; } zprep(KF+2,zi,zn); }
#endif
  put_section(o,cnt.b,cnt.n,0); for(int f=0;f<=KF;f++) put_section(o,col[f].b?col[f].b:(unsigned char*)"",col[f].n,f==KF);
  free(cnt.b); for(int f=0;f<=KF;f++) free(col[f].b); }
static size_t log_dec(const unsigned char*p,unsigned char*out){
  unsigned char endnl=*p++;
#if defined(PURE_C_FAST)
  zdprep(p,KF+2);
#endif
  size_t nc; unsigned char*cnt; unsigned char*col[KF+1]; size_t cn[KF+1],cp[KF+1];
  { SJ sj[KF+2]; pthread_t th[KF+2]; for(int k=0;k<KF+2;k++){ sj[k].p=p; uint64_t L; memcpy(&L,p+9,8); p+=17+L; pthread_create(&th[k],0,sj_run,&sj[k]); }
    for(int k=0;k<KF+2;k++) pthread_join(th[k],0);                      /* every section decodes at once */
    cnt=sj[0].out; nc=sj[0].n; for(int f=0;f<=KF;f++){ col[f]=sj[f+1].out; cn[f]=sj[f+1].n; cp[f]=0; } }
  unsigned char*pv[KF+1]; size_t pl[KF+1]; for(int i=0;i<=KF;i++){pv[i]=(unsigned char*)"";pl[i]=0;}
  size_t o=0;
  for(size_t L=0;L<nc;L++){ int parts=cnt[L];
    for(int f=0;f<parts;f++){ if(f) out[o++]=' ';
      unsigned char*s=col[f]+cp[f]; size_t k=0; while(s[k]!='\n')k++; cp[f]+=k+1;
      unsigned char*v=out+o;
      if(k==1&&s[0]==1){ memcpy(v,pv[f],pl[f]); o+=pl[f]; }
      else if(s[0]==2){ char tmp[24]; memcpy(tmp,s+1,k-1); tmp[k-1]=0; char tp[20]; memcpy(tp,pv[f],pl[f]); tp[pl[f]]=0;
        long long val=atoll(tp)+atoll(tmp); char buf[24]; snprintf(buf,sizeof buf,"%0*lld",(int)pl[f],val); memcpy(v,buf,pl[f]); o+=pl[f]; }
      else { size_t q=(s[0]==3)?1:0; memcpy(v,s+q,k-q); o+=k-q; }
      pv[f]=v; pl[f]=(size_t)(out+o-v); }
    if(L+1<nc||endnl) out[o++]='\n'; }
  return o; }
/* ---- JSON mode: the float law ---- */
typedef struct { uint32_t key; int in, esc; uint32_t h; } Trk;      /* last complete JSON string = the field key */
static inline void trk(Trk*t,unsigned char c){ if(t->in){ if(t->esc) t->esc=0; else if(c=='\\') t->esc=1; else if(c=='"'){ t->in=0; t->key=t->h; } else t->h=(t->h^c)*16777619u; }
  else if(c=='"'){ t->in=1; t->h=2166136261u; } }
#define MF 1024
typedef struct { uint32_t key[MF]; int nf; uint32_t*v[MF]; size_t n[MF],cap[MF]; } Flds;
static int fid(Flds*F,uint32_t k){ for(int i=0;i<F->nf;i++) if(F->key[i]==k) return i; if(F->nf<MF){F->key[F->nf]=k;return F->nf++;} return MF-1; }
static void json_enc(const unsigned char*in,size_t n,Buf*o){
  Buf tx={0}; Flds*F=calloc(1,sizeof(Flds)); Trk t={0,0,0,0}; unsigned char prevns=0;
  for(size_t i=0;i<n;){ unsigned char c=in[i];
    if(!t.in && (c=='-'||DIG[c]) && (prevns==':'||prevns==','||prevns=='[')){
      size_t j=i; int fl=0; while(j<n&&(DIG[in[j]]||in[j]=='-'||in[j]=='+'||in[j]=='.'||in[j]=='e'||in[j]=='E')){ fl|=in[j]=='.'||in[j]=='e'||in[j]=='E'; j++; }
      int len=(int)(j-i);
      if(fl && len<40){ char tok[48]; memcpy(tok,in+i,len); tok[len]=0; double d=strtod(tok,0); float f=(float)d;
        if(isfinite(d) && (double)f==d && is_repr(tok,len,d)){ uint32_t u; memcpy(&u,&f,4); int k=fid(F,t.key);
          if(F->n[k]==F->cap[k]){F->cap[k]=F->cap[k]*2+256;F->v[k]=realloc(F->v[k],F->cap[k]*4);} F->v[k][F->n[k]++]=L_ORD32(u);
          bput1(&tx,1); prevns=in[j-1]; i=j; continue; } }
      bput(&tx,in+i,len); prevns=in[j-1]; i=j; continue; }
    if(c==1||c==2) bput1(&tx,2); bput1(&tx,c); trk(&t,c); if(c!=' '&&c!='\n'&&c!='\t'&&c!='\r') prevns=c; i++; }
  Buf fb={0}; uint32_t nf=F->nf; bput(&fb,&nf,4); for(int k=0;k<F->nf;k++){ uint64_t m=F->n[k]; bput(&fb,&m,8); }
  for(int k=0;k<F->nf;k++) for(int pl=3;pl>=0;pl--) for(size_t q=0;q<F->n[k];q++) bput1(&fb,(unsigned char)(F->v[k][q]>>(8*pl)));
#if defined(PURE_C_FAST)
  { const unsigned char*zi[2]={tx.b?tx.b:(unsigned char*)"",fb.b?fb.b:(unsigned char*)""}; size_t zn[2]={tx.n,fb.n}; zprep(2,zi,zn); }
#endif
  put_section(o,tx.b,tx.n,1); put_section(o,fb.b,fb.n,0); free(tx.b); free(fb.b); for(int k=0;k<F->nf;k++) free(F->v[k]); free(F); }
typedef struct { uint32_t u; unsigned char L, ok; char s[27]; } FC;   /* 32 bytes */
#define FCB 18
static __thread FC*FCT;
static size_t json_dec(const unsigned char*p,unsigned char*out){
  if(!FCT) FCT=calloc((size_t)1<<FCB,sizeof(FC));
  size_t tn,fn;
#if defined(PURE_C_FAST)
  zdprep(p,2);
#endif
  unsigned char*tx=get_section(&p,&tn); unsigned char*fb=get_section(&p,&fn);
  uint32_t nf; memcpy(&nf,fb,4); uint64_t cnt[MF]; const unsigned char*base[MF]; size_t cur[MF]; size_t off=4+8*(size_t)nf;
  for(uint32_t k=0;k<nf;k++){ memcpy(&cnt[k],fb+4+8*k,8); base[k]=fb+off; off+=4*cnt[k]; cur[k]=0; }
  Flds*F=calloc(1,sizeof(Flds)); Trk t={0,0,0,0}; size_t o=0;
  for(size_t i=0;i<tn;i++){ unsigned char c=tx[i];
    if(c==2){ c=tx[++i]; out[o++]=c; trk(&t,c); continue; }
    if(c==1){ int k=fid(F,t.key); uint64_t m=cnt[k]; size_t q=cur[k]++;
      uint32_t ov=(uint32_t)base[k][q]<<24|(uint32_t)base[k][m+q]<<16|(uint32_t)base[k][2*m+q]<<8|base[k][3*m+q];
      uint32_t u=L_UNORD32(ov); FC*e=&FCT[(u*2654435761u)>>(32-FCB)];                 /* exact memo: same float -> same text */
      if(!(e->ok&&e->u==u)){ float f; memcpy(&f,&u,4); char r[48]; int L=short_repr((double)f,r); if(L<=27){memcpy(e->s,r,L);e->L=(unsigned char)L;e->u=u;e->ok=1;} else {memcpy(out+o,r,L); o+=L; continue;} }
      memcpy(out+o,e->s,e->L); o+=e->L; continue; }
    out[o++]=c; trk(&t,c); }
  free(F); return o; }
/* one chunk <-> one FLG1 record (route + sections), as before */
static void fl_enc_chunk(const unsigned char*in,size_t n,Buf*o){
#if defined(PURE_C_FAST)
  zq_k=0; zd_k=0;
#endif
  int mode=route_of(in,n); uint64_t N=n; bput(o,"FLG1",4); bput1(o,(unsigned char)mode); bput(o,&N,8);
  if(mode==0) json_enc(in,n,o); else if(mode==1) log_enc(in,n,o); else put_section(o,in,n,1); }
static size_t fl_dec_chunk(const unsigned char*in,unsigned char**outp,size_t*Np){
#if defined(PURE_C_FAST)
  zq_k=0; zd_k=0;
#endif
  int mode=in[4]; uint64_t N; memcpy(&N,in+5,8); unsigned char*out=malloc(N+256); const unsigned char*p=in+13; size_t on;
  if(mode==0) on=json_dec(p,out); else if(mode==1) on=log_dec(p,out); else { size_t k; unsigned char*t=get_section(&p,&k); free(out); out=t; on=k; }
  *outp=out; *Np=N; return on; }
typedef struct { unsigned char*in; size_t n; int dec; Buf o; unsigned char*out; size_t on; uint32_t crc; } PJ;
static uint32_t CRCT[256];
#if defined(__ARM_FEATURE_CRC32)
#include <arm_acle.h>
static uint32_t crc32b(const unsigned char*p,size_t n){ uint32_t c=0xFFFFFFFFu; size_t i=0; for(;i+8<=n;i+=8){ uint64_t v; memcpy(&v,p+i,8); c=__crc32d(c,v); } for(;i<n;i++) c=__crc32b(c,p[i]); return c^0xFFFFFFFFu; }
#else
static uint32_t crc32b(const unsigned char*p,size_t n){ if(!CRCT[1]) for(uint32_t i=0;i<256;i++){ uint32_t c=i; for(int k=0;k<8;k++) c=c&1?0xEDB88320u^(c>>1):c>>1; CRCT[i]=c; }
  uint32_t c=0xFFFFFFFFu; for(size_t i=0;i<n;i++) c=CRCT[(c^p[i])&255]^(c>>8); return c^0xFFFFFFFFu; }
#endif   /* one chunk job */
static void*pj_run(void*a){ PJ*j=a; if(!j->dec){ memset(&j->o,0,sizeof j->o); fl_enc_chunk(j->in,j->n,&j->o); }
  else { size_t N; j->on=fl_dec_chunk(j->in,&j->out,&N); } return 0; }
/* streaming container FLG2: [FLG2] then records [u64 raw][u64 len][FLG1 record], ended by raw=0.
   The input is read and written one chunk at a time, so memory stays bounded whatever the file size. */
int main(int argc,char**argv){
  if(argc<4){fprintf(stderr,"fluidlog c|d IN OUT\n");return 1;}
  ff_init(); for(int c=0;c<256;c++) DIG[c]=(unsigned char)L_ISDIG(c);
  CODR=getenv("CODER")?atoi(getenv("CODER")):2;
  NTH=getenv("THREADS")?atoi(getenv("THREADS")):(int)sysconf(_SC_NPROCESSORS_ONLN);
  size_t CH=(size_t)(getenv("CHUNK_MB")?atoi(getenv("CHUNK_MB")):1024)<<20;
  { struct stat ss; if(strcmp(argv[2],"-") && !stat(argv[2],&ss) && !S_ISREG(ss.st_mode)) argv[2]="-"; }
  if(strcmp(argv[2],"-") && strcmp(argv[3],"-")){ struct stat hs; char mg[4]={0}; FILE*hf=fopen(argv[2],"rb"); if(hf){ if(fread(mg,1,4,hf)){} fclose(hf); }
    int big_text=0; if(argv[1][0]=='c' && !stat(argv[2],&hs) && (size_t)hs.st_size>((size_t)64<<20)){ unsigned char*sm=malloc(65536); FILE*sf=fopen(argv[2],"rb"); size_t k=sf?fread(sm,1,65536,sf):0; if(sf) fclose(sf); big_text = route_of(sm,k)==2; free(sm); }
    if(big_text && !getenv("NO_HIVE")){   /* the ROUTE law: text goes to the hive, logs and JSON keep their field coders (streamed) */ FILE*g=fopen(argv[3],"wb"); int r=hive_c(argv[2],g); fclose(g); return r; }
    if(argv[1][0]=='d' && !memcmp(mg,"FLH1",4)){ FILE*g=fopen(argv[3],"wb"); int r=hive_d(argv[2],g); fclose(g); return r; } }
  int isin=!strcmp(argv[2],"-"), isout=!strcmp(argv[3],"-");
  FILE*f=isin?stdin:fopen(argv[2],"rb"); if(!f){perror(argv[2]);return 1;} FILE*g=isout?stdout:fopen(argv[3],"wb"); if(!g){perror(argv[3]);return 1;}
  int cores=getenv("THREADS")?atoi(getenv("THREADS")):(int)sysconf(_SC_NPROCESSORS_ONLN); if(cores<1)cores=1; int memu=(int)((getenv("MEM_MB")?atol(getenv("MEM_MB")):4096)/(3*(CH>>20))); if(memu>1023)memu=1023;
  int K=L_INFLIGHT((cores>63?63:cores)|memu<<6); NTH=cores;             /* chunks in flight (machine-authored INFLIGHT law); the shared word stage gets every core */
  /* FLG3 record: [u64 raw][u64 len][u32 crc32(compressed)][u32 crc32(raw)][len bytes]; ended by raw=0, then u64 total raw. */
  if(argv[1][0]=='c'){ size_t tot=0,zt=0; fwrite("FLG3",1,4,g); PJ*J=calloc(K,sizeof(PJ)); pthread_t*T=calloc(K,sizeof(pthread_t)); int eof=0;
    while(!eof){ int m=0; for(;m<K;m++){ J[m].in=malloc(CH+64); size_t n=0,r; while(n<CH && (r=fread(J[m].in+n,1,CH-n,f))>0) n+=r; J[m].n=n; if(!n){free(J[m].in);eof=1;break;} J[m].dec=0; pthread_create(&T[m],0,pj_run,&J[m]); }
      for(int i=0;i<m;i++){ pthread_join(T[i],0); uint64_t R=J[i].n,L=J[i].o.n; uint32_t cz=crc32b(J[i].o.b,L), cr=crc32b(J[i].in,R);
        fwrite(&R,8,1,g); fwrite(&L,8,1,g); fwrite(&cz,4,1,g); fwrite(&cr,4,1,g); fwrite(J[i].o.b,1,J[i].o.n,g); free(J[i].o.b); free(J[i].in); tot+=J[i].n; zt+=24+L; }
      if(m<K) eof=1; }
    uint64_t z=0,T64=tot; fwrite(&z,8,1,g); fwrite(&T64,8,1,g); if(fflush(g)||ferror(g)){fprintf(stderr,"write error\n");return 1;} if(!isout) fclose(g); fprintf(stderr,"in %zu out %zu (in flight %d)\n",tot,zt+20,K); }
  else { char mg[4]; if(fread(mg,1,4,f)!=4||(memcmp(mg,"FLG3",4)&&memcmp(mg,"FLG2",4))){fprintf(stderr,"fluidlog: not a fluidlog archive\n");return 2;}
    int v3=!memcmp(mg,"FLG3",4); off_t fsz=-1; struct stat fs; if(!isin && !fstat(fileno(f),&fs) && S_ISREG(fs.st_mode)) fsz=fs.st_size;
    #define BAD(msg) do{ fprintf(stderr,"fluidlog: corrupt archive (%s)\n",msg); if(!isout){fclose(g); unlink(argv[3]);} return 2; }while(0)
    PJ*J=calloc(K,sizeof(PJ)); pthread_t*T=calloc(K,sizeof(pthread_t)); int end=0; uint64_t got=0;
    while(!end){ int m=0; for(;m<K;m++){ uint64_t R,L; uint32_t cz=0,cr=0; if(fread(&R,8,1,f)!=1) BAD("truncated");
        if(!R){ end=1; break; }
        if(fread(&L,8,1,f)!=1) BAD("truncated"); if(v3 && (fread(&cz,4,1,f)!=1||fread(&cr,4,1,f)!=1)) BAD("truncated");
        if(R>((uint64_t)8<<30) || L>R+R/2+((uint64_t)64<<20) || (fsz>=0 && (off_t)L>fsz)) BAD("bad length");
        J[m].in=malloc(L+64); if(!J[m].in) BAD("length too large"); if(fread(J[m].in,1,L,f)!=L) BAD("truncated");
        if(v3 && crc32b(J[m].in,L)!=cz) BAD("CRC-32 mismatch before decoding");
        J[m].n=R; J[m].crc=cr; J[m].dec=1; got+=R; pthread_create(&T[m],0,pj_run,&J[m]); }
      int bad=0; for(int i=0;i<m;i++){ pthread_join(T[i],0); if(J[i].on!=J[i].n || (v3 && crc32b(J[i].out,J[i].on)!=J[i].crc)) bad=1; }
      if(bad) BAD("CRC-32 mismatch after decoding");
      for(int i=0;i<m;i++){ fwrite(J[i].out,1,J[i].on,g); free(J[i].out); free(J[i].in); } }
    if(v3){ uint64_t tt; if(fread(&tt,8,1,f)!=1||tt!=got) BAD("bad trailer"); }
    if(fflush(g)||ferror(g)){fprintf(stderr,"write error\n");return 1;} if(!isout) fclose(g); if(!isin) fclose(f); }
  return 0; }
