#include <sys/wait.h>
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
#if defined(PURE_C_FAST)
static const int NUMV=0;
#else
static int NUMV=1;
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
/* SEP: x = pipe_stable | tab_stable<<1 -> 0 space, 1 pipe, 2 tab (machine-authored, exact on all 4 inputs) */
static inline int L_SEP(int x){ return (x - (x & (x >> 1))); }
static int stable(const unsigned char*in,size_t n,unsigned char c){ size_t m=n<65536?n:65536; int cnt[64]={0}, lines=0, k=0;
  for(size_t i=0;i<m;i++){ if(in[i]==c) k++; if(in[i]=='\n'){ cnt[k<63?k:63]++; lines++; k=0; } }
  if(lines<20) return 0; int best=1; for(int j=1;j<64;j++) if(cnt[j]>cnt[best]) best=j; return cnt[best]*100>=lines*95; }
static int route_of(const unsigned char*in,size_t n){
  size_t m=n<65536?n:65536; int lines=0,brace=0,logl=0; size_t dig=0;
  for(size_t i=0;i<m;){ size_t j=i; int sp=0; while(j<m&&in[j]!='\n'){ sp+=in[j]==' '; dig+=DIG[in[j]]; j++; }
    if(j>i){ lines++; brace+=in[i]=='{'; logl+=sp>=4; } i=j+1; }
  int jsonl = lines>0 && brace*10>=lines*9, loglike = lines>0 && ((logl*10>=lines*8 && dig*10>=m) || (NUMV && (stable(in,n,'|') || stable(in,n,'\t'))));
  return L_ROUTE(jsonl | loglike<<1); }
typedef struct { const unsigned char*p; unsigned char*out; size_t n; } SJ;
static void*sj_run(void*a){ SJ*j=a; const unsigned char*q=j->p; j->out=get_section(&q,&j->n); return 0; }
/* NUMACT: x = eq | numw<<1 | shp<<2 -> 0 repeat, 1 whole-number delta, 3 digit-run deltas, 2 literal (machine-authored, exact on all 8 inputs) */
static inline int L_NUMACT(int x){ return ((x & (-x)) - (1 ^ ((x - 1) >> 31))); }
/* digit skeleton: same non-digit bytes in the same order and the same number of digit runs */
static int same_shape(const unsigned char*a,size_t al,const unsigned char*b,size_t bl,int*runs){ size_t i=0,j=0; int r=0;
  while(i<al && j<bl){ int da=DIG[a[i]], db=DIG[b[j]]; if(da!=db) return 0;
    if(da){ size_t i0=i,j0=j; while(i<al&&DIG[a[i]])i++; while(j<bl&&DIG[b[j]])j++; if(i-i0>18||j-j0>18) return 0; r++; } else { if(a[i]!=b[j]) return 0; i++; j++; } }
  *runs=r; return i==al && j==bl && r>0; }
static long long rd(const unsigned char*s,size_t n){ long long v=0; for(size_t i=0;i<n;i++) v=v*10+(s[i]-'0'); return v; }
/* ---- LOG mode: the FIELD law ---- */
#define KF 9
static int alldig(const unsigned char*s,size_t k){ if(!k) return 0; for(size_t i=0;i<k;i++) if(!DIG[s[i]]) return 0; return 1; }
/* REF: x = tpl_seen | tpl_has_field<<1 | full<<2 -> 1 previous line of the same template, 0 previous line (machine-authored, exact on all 8) */
static inline int L_REF(int x){ return (1 + ((-(x ^ 3)) >> 31)); }
#define TID 4096
typedef struct { const unsigned char*v[KF+1]; size_t l[KF+1]; int parts; } Tpl;
static uint32_t skel(const unsigned char*s,size_t n){ uint32_t h=2166136261u; int k=0; for(size_t i=0;i<n&&k<64;i++) if(!DIG[s[i]]){ h=(h^s[i])*16777619u; k++; } return h; }
/* one token in the delta coding against reference (rv,rl): writes col (+ digit runs to nm) */
static void code_tok(const unsigned char*v,size_t vl,const unsigned char*rv,size_t rl,Buf*col,Buf*nm,int numv){
  char num[32]; int eq = vl==rl && !memcmp(v,rv,vl), numw = vl==rl && vl<=18 && alldig(v,vl) && alldig(rv,rl);
  int runs=0, shp = numv && !eq && !numw && same_shape(v,vl,rv,rl,&runs);
  int act = numv ? L_NUMACT(eq | numw<<1 | shp<<2) : L_FIELD(eq | numw<<1);
  if(act==3){ bput1(col,4); size_t i2=0,j2=0;
    while(i2<vl){ if(!DIG[v[i2]]){ i2++; j2++; continue; } size_t a0=i2,b0=j2; while(i2<vl&&DIG[v[i2]])i2++; while(j2<rl&&DIG[rv[j2]])j2++;
      int k; if(i2-a0==j2-b0) k=snprintf(num,sizeof num,"%lld",rd(v+a0,i2-a0)-rd(rv+b0,j2-b0)); else { num[0]='L'; memcpy(num+1,v+a0,i2-a0); k=(int)(i2-a0)+1; }
      bput(nm,num,k); bput1(nm,'\n'); } }
  else if(act==0) bput1(col,1);
  else if(act==1){ char t1[20],t2[20]; memcpy(t1,v,vl); t1[vl]=0; memcpy(t2,rv,rl); t2[rl]=0; int k=snprintf(num,sizeof num,"%lld",atoll(t1)-atoll(t2)); bput1(col,2); bput(col,num,k); }
  else { if(vl&&v[0]>=1&&v[0]<=4) bput1(col,3); bput(col,v,vl); }
  bput1(col,'\n'); }
static void log_enc(const unsigned char*in,size_t n,Buf*o,unsigned char SP,int TP,int*pick){
  Buf cnt={0},tids={0},col[KF+1],nm[KF+1],ca[KF+1],dm={0}; memset(col,0,sizeof col); memset(nm,0,sizeof nm); memset(ca,0,sizeof ca);
  const unsigned char*pv[KF+1]; size_t pl[KF+1]; for(int i=0;i<=KF;i++){pv[i]=(const unsigned char*)"";pl[i]=0;}
  Tpl*T=NUMV?calloc(TID,sizeof(Tpl)):0; uint32_t*hk=NUMV?calloc(2*TID,4):0; int16_t*hv=NUMV?calloc(2*TID,2):0; int ntid=0;
  for(size_t i=0;i<n;){ size_t e=i; while(e<n&&in[e]!='\n')e++;
    int tid=TID-1;
    if(NUMV && TP){ uint32_t h=skel(in+i,e-i)|1; uint32_t q=(h*2654435761u)>>(32-13);
      for(;;){ if(!hk[q]){ if(ntid<TID-1){ hk[q]=h; hv[q]=(int16_t)ntid++; tid=hv[q]; } break; } if(hk[q]==h){ tid=hv[q]; break; } q=(q+1)&(2*TID-1); }
      unsigned char tb[2]={(unsigned char)(tid>>8),(unsigned char)tid}; bput(&tids,tb,2); }
    else if(NUMV){ tid=TID-1; }
    int parts=0; size_t s=i; const unsigned char*lv[KF+1]; size_t ll[KF+1];
    while(1){ size_t t=s; if(parts<KF) while(t<e&&in[t]!=SP)t++; else t=e;
      const unsigned char*v=in+s; size_t vl=t-s; int f=parts;
      if(NUMV){ code_tok(v,vl,pv[f],pl[f],&ca[f],&dm,0);                           /* plain coding, position reference */
        int r=L_REF((T[tid].parts>0) | (f<T[tid].parts)<<1 | (tid==TID-1)<<2);
        code_tok(v,vl,r?T[tid].v[f]:pv[f],r?T[tid].l[f]:pl[f],&col[f],&nm[f],1); }  /* digit-run coding, REF-chosen reference */
      else code_tok(v,vl,pv[f],pl[f],&col[f],&dm,0);
      lv[f]=v; ll[f]=vl; pv[f]=v; pl[f]=vl; parts++;
      if(t>=e) break; s=t+1; }
    if(NUMV && tid!=TID-1){ for(int f=0;f<parts;f++){ T[tid].v[f]=lv[f]; T[tid].l[f]=ll[f]; } T[tid].parts=parts; }
    bput1(&cnt,(unsigned char)parts); i=e+1; }
  unsigned char endnl = n && in[n-1]=='\n'; bput1(o,endnl); if(NUMV){ bput1(o,SP); bput1(o,(unsigned char)TP); }
#if defined(PURE_C_FAST)
  { const unsigned char*zi[KF+2]; size_t zn[KF+2]; zi[0]=cnt.b?cnt.b:(unsigned char*)""; zn[0]=cnt.n; for(int f=0;f<=KF;f++){ zi[f+1]=col[f].b?col[f].b:(unsigned char*)""; zn[f+1]=col[f].n; } zprep(KF+2,zi,zn); }
#endif
  put_section(o,cnt.b,cnt.n,0); if(!NUMV) for(int f=0;f<=KF;f++) put_section(o,col[f].b?col[f].b:(unsigned char*)"",col[f].n,f==KF);
  if(NUMV){ if(TP) put_section(o,tids.b?tids.b:(unsigned char*)"",tids.n,0);
    for(int f=0;f<=KF;f++){                                                       /* superset: per field, keep the smaller coding */
      Buf A={0},B={0}; int useB;
      if(pick && pick[f]>=0) useB=pick[f];                                          /* chosen on the sample */
      else { put_section(&A,ca[f].b?ca[f].b:(unsigned char*)"",ca[f].n,f==KF);
        put_section(&B,col[f].b?col[f].b:(unsigned char*)"",col[f].n,f==KF); put_section(&B,nm[f].b?nm[f].b:(unsigned char*)"",nm[f].n,0);
        useB = B.n<A.n; if(pick) pick[f]=useB; free(A.b); free(B.b); memset(&A,0,sizeof A); memset(&B,0,sizeof B); }
      if(useB){ put_section(&B,col[f].b?col[f].b:(unsigned char*)"",col[f].n,f==KF); put_section(&B,nm[f].b?nm[f].b:(unsigned char*)"",nm[f].n,0); bput1(o,1); bput(o,B.b,B.n); }
      else { put_section(&A,ca[f].b?ca[f].b:(unsigned char*)"",ca[f].n,f==KF); bput1(o,0); bput(o,A.b,A.n); }
      free(A.b); free(B.b); } }
  free(cnt.b); free(tids.b); free(dm.b); free(T); free(hk); free(hv); for(int f=0;f<=KF;f++){ free(col[f].b); free(nm[f].b); free(ca[f].b); } }
static size_t log_dec(const unsigned char*p,unsigned char*out,int nv){
  unsigned char endnl=*p++; unsigned char SP=nv?*p++:' '; int TP=nv?*p++:0;
#if defined(PURE_C_FAST)
  zdprep(p,KF+2);
#endif
  size_t nc; unsigned char*cnt; unsigned char*col[KF+1]; size_t cn[KF+1],cp[KF+1]; unsigned char*tids=0;
  unsigned char*nmc[KF+1]; size_t nmp[KF+1]; int fl[KF+1]; memset(fl,0,sizeof fl);
  { SJ sj[2*KF+4]; pthread_t th[2*KF+4]; int NS=0, ci[KF+1], ni[KF+1], ti=-1;
    #define SEC(idx) do{ sj[NS].p=p; uint64_t L; memcpy(&L,p+9,8); p+=17+L; idx=NS; pthread_create(&th[NS],0,sj_run,&sj[NS]); NS++; }while(0)
    int c0; SEC(c0); (void)c0; if(TP) SEC(ti);
    for(int f=0;f<=KF;f++){ if(nv){ fl[f]=*p++; } SEC(ci[f]); ni[f]=-1; if(fl[f]) SEC(ni[f]); }
    for(int k=0;k<NS;k++) pthread_join(th[k],0);                      /* every section decodes at once */
    cnt=sj[0].out; nc=sj[0].n; if(TP) tids=sj[ti].out;
    for(int f=0;f<=KF;f++){ col[f]=sj[ci[f]].out; cn[f]=sj[ci[f]].n; cp[f]=0; nmc[f]=fl[f]?sj[ni[f]].out:0; nmp[f]=0; } }
  unsigned char*pv[KF+1]; size_t pl[KF+1]; for(int i=0;i<=KF;i++){pv[i]=(unsigned char*)"";pl[i]=0;}
  Tpl*T=nv?calloc(TID,sizeof(Tpl)):0;
  size_t o=0;
  for(size_t L=0;L<nc;L++){ int parts=cnt[L]; int tid=TP?(tids[2*L]<<8|tids[2*L+1]):TID-1; const unsigned char*lv[KF+1]; size_t ll[KF+1];
    for(int f=0;f<parts;f++){ if(f) out[o++]=SP;
      const unsigned char*rv=pv[f]; size_t rl=pl[f];
      if(fl[f] && L_REF((T[tid].parts>0) | (f<T[tid].parts)<<1 | (tid==TID-1)<<2)){ rv=T[tid].v[f]; rl=T[tid].l[f]; }
      unsigned char*s=col[f]+cp[f]; size_t k=0; while(s[k]!='\n')k++; cp[f]+=k+1;
      unsigned char*v=out+o;
      if(k==1&&s[0]==4){ const unsigned char*q=rv; size_t ql=rl,j2=0;
        while(j2<ql){ if(!DIG[q[j2]]){ out[o++]=q[j2++]; continue; } size_t b0=j2; while(j2<ql&&DIG[q[j2]])j2++;
          unsigned char*e=nmc[f]+nmp[f]; size_t el=0; while(e[el]!='\n')el++; nmp[f]+=el+1;
          if(e[0]=='L'){ memcpy(out+o,e+1,el-1); o+=el-1; }
          else { char tb[24]; memcpy(tb,e,el); tb[el]=0; long long val=rd(q+b0,j2-b0)+atoll(tb); char buf[24]; snprintf(buf,sizeof buf,"%0*lld",(int)(j2-b0),val); memcpy(out+o,buf,j2-b0); o+=j2-b0; } } }
      else if(k==1&&s[0]==1){ memmove(v,rv,rl); o+=rl; }
      else if(s[0]==2){ char tmp[24]; memcpy(tmp,s+1,k-1); tmp[k-1]=0; char tp[20]; memcpy(tp,rv,rl); tp[rl]=0;
        long long val=atoll(tp)+atoll(tmp); char buf[24]; snprintf(buf,sizeof buf,"%0*lld",(int)rl,val); memcpy(v,buf,rl); o+=rl; }
      else { size_t q=(s[0]==3)?1:0; memcpy(v,s+q,k-q); o+=k-q; }
      pv[f]=v; pl[f]=(size_t)(out+o-v); lv[f]=v; ll[f]=pl[f]; }
    if(nv && tid!=TID-1){ for(int f=0;f<parts;f++){ T[tid].v[f]=lv[f]; T[tid].l[f]=ll[f]; } T[tid].parts=parts; }
    if(L+1<nc||endnl) out[o++]='\n'; }
  free(T); return o; }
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
#include "tslog.h"
#include <time.h>
static double now_s(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }
static inline int L_GATE(int x){ return (1 + ((31 - x) >> 31)); }   /* machine-authored: 1 = new layout when the mini-trial ratio is under 32/32 */
static void fl_enc_chunk(const unsigned char*in,size_t n,Buf*o){
#if defined(PURE_C_FAST)
  zq_k=0; zd_k=0;
#endif
  int mode=route_of(in,n); if(mode==1 && NUMV) mode=3; uint64_t N=n; bput(o,"FLG1",4); bput1(o,(unsigned char)mode); bput(o,&N,8);
  if(mode==0) json_enc(in,n,o);
  else if(mode==3){ int sp=L_SEP(stable(in,n,'|') | stable(in,n,'\t')<<1); unsigned char c=sp==2?'\t':sp==1?'|':' ';
    int MAX=getenv("FL_MAX")!=0; size_t m=n; const unsigned char*smp=in; unsigned char*sbuf=0;
    size_t PIECE=n>((size_t)256<<20)?((size_t)8<<20):((size_t)2<<20);                        /* bigger pieces for big chunks */
    if(!MAX && n>((size_t)8<<20)){ sbuf=malloc(PIECE*4+((size_t)1<<20)); m=0;                            /* pick on four 2 MB pieces spread over the chunk (FL_MAX=1: whole chunk) */
      for(int k=0;k<4;k++){ size_t a=n/4*k, b; while(a>0 && a<n && in[a-1]!='\n') a++; b=a+PIECE; if(b>n) b=n; while(b<n && in[b-1]!='\n') b++; if(b-a>PIECE+((size_t)1<<18)) b=a+PIECE+((size_t)1<<18); memcpy(sbuf+m,in+a,b-a); m+=b-a; }
      smp=sbuf; }
    double T0=now_s(); unsigned char cs[2]={c,' '}; size_t best=(size_t)-1; int bc=0,bt=0;
    int pk[4][KF+1], bp[KF+1];
    int gate=-1, msp=-1;                                                                                  /* GATE law (machine-authored): mini-trial on 1 MB picks the layout family */
    if(!MAX && !getenv("NO_GATE") && m>((size_t)2<<20)){ unsigned char*mb=malloc((size_t)1<<21); size_t mm=0;
      for(int k=0;k<4;k++){ size_t a=m/4*k,b; while(a>0&&a<m&&smp[a-1]!='\n') a++; b=a+((size_t)1<<18); if(b>m) b=m; while(b<m&&smp[b-1]!='\n') b++; if(b-a>((size_t)3<<18)) b=a+((size_t)3<<18); memcpy(mb+mm,smp+a,b-a); mm+=b-a; }
      size_t Lm=(size_t)-1,Tm=(size_t)-1; int tq[KF+1];
      for(int ci=0;ci<(c!=' '?2:1);ci++) for(int tp=0;tp<2;tp++){ for(int f=0;f<=KF;f++) tq[f]=-1; Buf b={0}; log_enc(mb,mm,&b,cs[ci],tp,tq); if(b.n<Lm) Lm=b.n; free(b.b); }
      for(int sp=0;sp<2;sp++){ Buf t={0}; if(ts_enc(mb,mm,&t,sp) && t.n<Tm){ Tm=t.n; msp=sp; } free(t.b); }
      if(Tm!=(size_t)-1 && Lm){ size_t q=Tm*32/Lm; if(q>63) q=63; gate=L_GATE((int)q); } else gate=0; free(mb);
      if(getenv("TDBG")) fprintf(stderr,"T gate %d L=%zu T=%zu %.2f\n",gate,Lm,Tm,now_s()-T0); }
    for(int ci=0;ci<(c!=' '?2:1);ci++) for(int tp=0;tp<2;tp++){ int*pp=pk[ci*2+tp]; for(int f=0;f<=KF;f++) pp[f]=-1; if(gate==1) continue;
      Buf b={0}; log_enc(smp,m,&b,cs[ci],tp,pp); if(getenv("TRDBG")) fprintf(stderr,"TR log %d %d %zu %zu\n",ci,tp,b.n,m); if(b.n<best){best=b.n;bc=ci;bt=tp;} free(b.b); }
    double T1=now_s(); if(getenv("FORCE_TS")) best=(size_t)-1;
    if(!getenv("NO_TS") && gate!=0){ int bs=-1; if(gate==1 && !getenv("FULL_SPLIT") && m>((size_t)16<<20)) bs=msp; else for(int sp=0;sp<2;sp++){ Buf t={0}; int okt=ts_enc(smp,m,&t,sp); if(getenv("TRDBG")) fprintf(stderr,"TR ts %d %zu %d\n",sp,t.n,okt); if(okt && t.n<best){ best=t.n; bs=sp; } free(t.b); }   /* template/shape streams, whole tokens or DELIM-cut, kept only when smaller on the sample */
      double T2=now_s(); if(getenv("TDBG")) fprintf(stderr,"T log-trials %.2f ts-trials %.2f\n",T1-T0,T2-T1);
      if(bs>=0){ free(sbuf); o->b[o->n-9]=4; if(ts_enc(in,n,o,bs)){ if(getenv("TDBG")) fprintf(stderr,"T ts-final %.2f\n",now_s()-T2); return; } o->b[o->n-9]=3; sbuf=0; } }
    if(gate==1){ best=(size_t)-1; for(int ci=0;ci<(c!=' '?2:1);ci++) for(int tp=0;tp<2;tp++){ int*pp=pk[ci*2+tp]; for(int f=0;f<=KF;f++) pp[f]=-1;   /* new layout failed: run the old-layout trials after all */
        Buf b={0}; log_enc(smp,m,&b,cs[ci],tp,pp); if(b.n<best){best=b.n;bc=ci;bt=tp;} free(b.b); } }
    free(sbuf);
    memcpy(bp,pk[bc*2+bt],sizeof bp); log_enc(in,n,o,cs[bc],bt,bp); }                                                   /* superset over {SEP choice, space} x {templates off, on} */
  else if(mode==1) log_enc(in,n,o,' ',0,0); else put_section(o,in,n,1); }
static size_t fl_dec_chunk(const unsigned char*in,unsigned char**outp,size_t*Np){
#if defined(PURE_C_FAST)
  zq_k=0; zd_k=0;
#endif
  int mode=in[4]; uint64_t N; memcpy(&N,in+5,8); unsigned char*out=malloc(N+256); const unsigned char*p=in+13; size_t on;
  if(mode==0) on=json_dec(p,out); else if(mode==4) on=ts_dec(p,out,N+256); else if(mode==1||mode==3) on=log_dec(p,out,mode==3); else { size_t k; unsigned char*t=get_section(&p,&k); free(out); out=t; on=k; }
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

/* ACCESS law (machine-authored, exact over all 128 masks): bit k of x set when 2^k MB chunks cost no size
   on the sample; returns the smallest such k (smallest chunk = cheapest random read), 7 when none. */
static inline int L_ACCESS(int x){ int p=((x + 128) & (128 - x)); return __builtin_popcount((unsigned)((p - 1))); }
static size_t cut_line(const unsigned char*in,size_t n,size_t want){ if(want>=n) return n; size_t q=want; while(q>0 && in[q-1]!='\n') q--; return q?q:want; }
static size_t sample_size(const unsigned char*in,size_t n,size_t ch){        /* encoded size of in[0..n) cut into line-aligned ch-byte chunks */
  size_t tot=0,o=0; int W=NTH>0?NTH:1; PJ*J=calloc(W,sizeof(PJ)); pthread_t*T=calloc(W,sizeof(pthread_t));
  while(o<n){ int m=0; for(;m<W && o<n;m++){ size_t c=cut_line(in+o,n-o,ch); J[m].in=(unsigned char*)in+o; J[m].n=c; J[m].dec=0; o+=c; pthread_create(&T[m],0,pj_run,&J[m]); }
    for(int i=0;i<m;i++){ pthread_join(T[i],0); tot+=J[i].o.n+24; free(J[i].o.b); } }
  free(J); free(T); return tot; }
static size_t pick_chunk(const char*path){                                  /* returns chunk bytes, chosen by the ACCESS law */
  FILE*f=fopen(path,"rb"); if(!f) return (size_t)1024<<20; struct stat st; if(fstat(fileno(f),&st)||!S_ISREG(st.st_mode)||st.st_size<((off_t)64<<20)){ fclose(f); return (size_t)1024<<20; }
  size_t n=(size_t)st.st_size; if(n>((size_t)256<<20)) n=(size_t)256<<20; unsigned char*b=malloc(n+64); n=fread(b,1,n,f); fclose(f); n=cut_line(b,n,n);
  const int ks[3]={3,5,6}; size_t sz[3],best=(size_t)-1;
  for(int i=0;i<3;i++){ sz[i]=sample_size(b,n,ks[i]==6?n:((size_t)1<<ks[i])<<20); if(sz[i]<best) best=sz[i]; }
  int mask=0; for(int i=0;i<3;i++) if(sz[i]<=best) mask|=1<<ks[i]; int k=L_ACCESS(mask); free(b);
  if(getenv("SECDBG")) fprintf(stderr,"access: 8MB %zu 32MB %zu whole %zu -> k=%d\n",sz[0],sz[1],sz[2],k);
  return k>=6?(size_t)1024<<20:((size_t)1<<k)<<20; }   /* bit 6 = whole file (inside the law's 7-bit domain) */
int main(int argc,char**argv){
  if(argc<4){fprintf(stderr,"fluidlog c|d IN OUT\n");return 1;}
  ff_init(); for(int c=0;c<256;c++) DIG[c]=(unsigned char)L_ISDIG(c);
#if !defined(PURE_C_FAST)
  if(getenv("NO_NUM")) NUMV=0;
#endif
  CODR=getenv("CODER")?atoi(getenv("CODER")):2;
  NTH=getenv("THREADS")?atoi(getenv("THREADS")):(int)sysconf(_SC_NPROCESSORS_ONLN);
  size_t CH=(size_t)(getenv("CHUNK_MB")?atoi(getenv("CHUNK_MB")):1024)<<20;
  { struct stat ss; if(strcmp(argv[2],"-") && !stat(argv[2],&ss) && !S_ISREG(ss.st_mode)) argv[2]="-"; }
  if(strcmp(argv[2],"-") && strcmp(argv[3],"-")){ struct stat hs; char mg[4]={0}; FILE*hf=fopen(argv[2],"rb"); if(hf){ if(fread(mg,1,4,hf)){} fclose(hf); }
    int big_text=0; if(argv[1][0]=='c' && !stat(argv[2],&hs) && (size_t)hs.st_size>((size_t)64<<20)){ unsigned char*sm=malloc(65536); FILE*sf=fopen(argv[2],"rb"); size_t k=sf?fread(sm,1,65536,sf):0; if(sf) fclose(sf); big_text = route_of(sm,k)==2; free(sm); }
    if(big_text && !getenv("NO_HIVE")){   /* the ROUTE law: text goes to the hive, logs and JSON keep their field coders (streamed) */ FILE*g=fopen(argv[3],"wb"); int r=hive_c(argv[2],g); fclose(g); return r; }
    if(argv[1][0]=='d' && !memcmp(mg,"FLH1",4)){ FILE*g=fopen(argv[3],"wb"); int r=hive_d(argv[2],g); fclose(g); return r; } }
  if(argv[1][0]=='x'){ /* fluidlog x ARCHIVE FIRST_LINE COUNT [OUT]: random access through the index, decodes only the chunks needed */
    if(argc<5){fprintf(stderr,"fluidlog x ARCHIVE FIRST_LINE COUNT [OUT]\n");return 1;}
    FILE*f=fopen(argv[2],"rb"); if(!f){perror(argv[2]);return 1;} FILE*g=argc>5&&strcmp(argv[5],"-")?fopen(argv[5],"wb"):stdout;
    uint64_t first=strtoull(argv[3],0,10), want=strtoull(argv[4],0,10), ixs, nck, total; char tg[4];
    if(fseeko(f,-12,SEEK_END)||fread(&ixs,8,1,f)!=1||fread(tg,1,4,f)!=4||memcmp(tg,"FLXE",4)){fprintf(stderr,"fluidlog: no index (archive made before the index)\n");return 2;}
    fseeko(f,(off_t)ixs,SEEK_SET); if(fread(tg,1,4,f)!=4||memcmp(tg,"FLX1",4)||fread(&nck,8,1,f)!=1||nck>(1u<<24)){fprintf(stderr,"fluidlog: corrupt index\n");return 2;}
    uint64_t*IX=malloc(16*(nck+1)); if(fread(IX,16,nck,f)!=nck||fread(&total,8,1,f)!=1){fprintf(stderr,"fluidlog: corrupt index\n");return 2;}
    NTH=(int)sysconf(_SC_NPROCESSORS_ONLN); uint64_t line=first, left=want;
    uint64_t c=0; while(c+1<nck && IX[2*(c+1)+1]<=first) c++;
    for(; c<nck && left; c++){ fseeko(f,(off_t)IX[2*c],SEEK_SET); uint64_t R,L; uint32_t cz,cr; if(fread(&R,8,1,f)!=1||fread(&L,8,1,f)!=1||fread(&cz,4,1,f)!=1||fread(&cr,4,1,f)!=1||L>R+R/2+((uint64_t)64<<20)){fprintf(stderr,"fluidlog: corrupt archive\n");return 2;}
      unsigned char*z=malloc(L+64); if(fread(z,1,L,f)!=L||crc32b(z,L)!=cz){fprintf(stderr,"fluidlog: corrupt archive (CRC-32)\n");return 2;}
      unsigned char*out; size_t N; size_t on=fl_dec_chunk(z,&out,&N); if(on!=R||crc32b(out,on)!=cr){fprintf(stderr,"fluidlog: corrupt archive (CRC-32)\n");return 2;}
      uint64_t ln=IX[2*c+1]; size_t p=0; while(ln<line && p<on){ if(out[p++]=='\n') ln++; }
      size_t q=p; while(q<on && left){ if(out[q++]=='\n'){ left--; line++; } } if(q==on && left && q>p && out[q-1]!='\n'){ left--; line++; }
      fwrite(out+p,1,q-p,g); free(out); free(z); }
    if(g!=stdout) fclose(g); fclose(f); return 0; }
  int isin=!strcmp(argv[2],"-"), isout=!strcmp(argv[3],"-");
  FILE*f=isin?stdin:fopen(argv[2],"rb"); if(!f){perror(argv[2]);return 1;} FILE*g=isout?stdout:fopen(argv[3],"wb"); if(!g){perror(argv[3]);return 1;}
  if(argv[1][0]=='c' && !isin && !getenv("CHUNK_MB")){ NTH=getenv("THREADS")?atoi(getenv("THREADS")):(int)sysconf(_SC_NPROCESSORS_ONLN); CH=pick_chunk(argv[2]);
    struct stat st; if(!isout && !stat(argv[2],&st) && st.st_size>((off_t)256<<20) && CH!=((size_t)32<<20)){   /* big file: keep the smaller of the law's choice and 32 MB chunks, measured on the real file */
      fclose(f); fclose(g); char ta[4096],tb[4096],mb[16]; snprintf(ta,sizeof ta,"%s.tmpA",argv[3]); snprintf(tb,sizeof tb,"%s.tmpB",argv[3]);
      const char*outs[2]={ta,tb}; size_t chs[2]={CH>>20,32}; off_t sz[2]={-1,-1};
      for(int i=0;i<2;i++){ pid_t pid=fork(); if(!pid){ snprintf(mb,sizeof mb,"%zu",chs[i]); setenv("CHUNK_MB",mb,1); { char*av[]={argv[0],"c",argv[2],(char*)outs[i],0}; execvp(argv[0],av); } _exit(127); }
        int stt=0; waitpid(pid,&stt,0); struct stat so; if(WIFEXITED(stt)&&!WEXITSTATUS(stt)&&!stat(outs[i],&so)) sz[i]=so.st_size; }
      int w=(sz[1]>=0&&(sz[0]<0||sz[1]<sz[0]))?1:0; if(sz[w]<0){ fprintf(stderr,"fluidlog: compression failed\n"); return 1; }
      if(rename(outs[w],argv[3])){ perror(argv[3]); return 1; } unlink(outs[1-w]);
      if(getenv("SECDBG")) fprintf(stderr,"bigfile: %zuMB %lld vs 32MB %lld -> %s\n",chs[0],(long long)sz[0],(long long)sz[1],w?"32MB":"law");
      return 0; } }
  int cores=getenv("THREADS")?atoi(getenv("THREADS")):(int)sysconf(_SC_NPROCESSORS_ONLN); if(cores<1)cores=1; int memu=(int)((getenv("MEM_MB")?atol(getenv("MEM_MB")):4096)/(3*(CH>>20))); if(memu>1023)memu=1023;
  int K=L_INFLIGHT((cores>63?63:cores)|memu<<6); NTH=cores;             /* chunks in flight (machine-authored INFLIGHT law); the shared word stage gets every core */
  /* FLG3 record: [u64 raw][u64 len][u32 crc32(compressed)][u32 crc32(raw)][len bytes]; ended by raw=0, then u64 total raw. */
  if(argv[1][0]=='c'){ size_t tot=0,zt=0; fwrite("FLG3",1,4,g); uint64_t woff=4, lines=0; Buf ix={0}; uint64_t nck=0; PJ*J=calloc(K,sizeof(PJ)); pthread_t*T=calloc(K,sizeof(pthread_t)); int eof=0;
    unsigned char*cy=malloc(CH+64); size_t cyn=0;
    while(!eof){ int m=0; for(;m<K;m++){ J[m].in=malloc(CH+64); size_t n=cyn,r; memcpy(J[m].in,cy,cyn); cyn=0; while(n<CH && (r=fread(J[m].in+n,1,CH-n,f))>0) n+=r;
        if(n==CH){ size_t q=n; while(q>0 && J[m].in[q-1]!='\n') q--; if(q<n && q>0){ cyn=n-q; memcpy(cy,J[m].in+q,cyn); n=q; } }   /* chunks end on a line: random reads start on a line */
        J[m].n=n; if(!n){free(J[m].in);eof=1;break;} J[m].dec=0; pthread_create(&T[m],0,pj_run,&J[m]); }
      for(int i=0;i<m;i++){ pthread_join(T[i],0); uint64_t R=J[i].n,L=J[i].o.n; uint32_t cz=crc32b(J[i].o.b,L), cr=crc32b(J[i].in,R);
        bput(&ix,&woff,8); bput(&ix,&lines,8); nck++; for(size_t q=0;q<R;q++) lines+=J[i].in[q]=='\n'; woff+=24+L;
        fwrite(&R,8,1,g); fwrite(&L,8,1,g); fwrite(&cz,4,1,g); fwrite(&cr,4,1,g); fwrite(J[i].o.b,1,J[i].o.n,g); free(J[i].o.b); free(J[i].in); tot+=J[i].n; zt+=24+L; }
      if(m<K) eof=1; }
    uint64_t z=0,T64=tot; fwrite(&z,8,1,g); fwrite(&T64,8,1,g);
    { uint64_t ixs=woff+16; fwrite("FLX1",1,4,g); fwrite(&nck,8,1,g); fwrite(ix.b,1,ix.n,g); fwrite(&lines,8,1,g); fwrite(&ixs,8,1,g); fwrite("FLXE",1,4,g); free(ix.b); }   /* index: chunk offsets + first line, read from the end */ if(fflush(g)||ferror(g)){fprintf(stderr,"write error\n");return 1;} if(!isout) fclose(g); fprintf(stderr,"in %zu out %zu (in flight %d)\n",tot,zt+20,K); }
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
