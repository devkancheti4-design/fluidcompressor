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
#include "pyrepr.h"
#include <zstd.h>
#include <math.h>
static int NTH;
typedef struct { unsigned char*b; size_t n,cap; } Buf;
static void bput(Buf*x,const void*p,size_t k){ if(x->n+k>x->cap){x->cap=(x->n+k)*2+4096;x->b=realloc(x->b,x->cap);} memcpy(x->b+x->n,p,k); x->n+=k; }
static void bput1(Buf*x,unsigned char c){ bput(x,&c,1); }
static unsigned char DIG[256];
/* ---- sections: each stream stored by whichever back end is smaller ---- */
static size_t zpack(const unsigned char*in,size_t n,unsigned char**out){
  ZSTD_CCtx*c=ZSTD_createCCtx(); ZSTD_CCtx_setParameter(c,ZSTD_c_compressionLevel,getenv("ZLV")?atoi(getenv("ZLV")):17); ZSTD_CCtx_setParameter(c,ZSTD_c_windowLog,27);
  ZSTD_CCtx_setParameter(c,ZSTD_c_enableLongDistanceMatching,1); ZSTD_CCtx_setParameter(c,ZSTD_c_nbWorkers,NTH);
  size_t cap=ZSTD_compressBound(n); *out=malloc(cap); size_t z=ZSTD_compress2(c,*out,cap,in,n); ZSTD_freeCCtx(c); return z; }
/* back end per stream: on streams over 16 MB the candidates race on the first 8 MB, and only the winner runs in full */
static size_t pack_with(int tag,const unsigned char*in,size_t n,unsigned char**z){
  if(tag=='Z') return zpack(in,n,z);
  *z=malloc(ff_bound(n)); return ff_pack(in,n,*z,(size_t)1000<<20,2,tag=='B',NTH); }
static void put_section(Buf*o,const unsigned char*in,size_t n,int allow_words){
  const int cand[3]={'Z','B','W'}; int nc=allow_words?3:2; int tag='Z';
  size_t m = n>((size_t)16<<20) ? ((size_t)8<<20) : n;
  if(m<n){ const unsigned char*e=in+m; while(m<n && *e!='\n'){m++;e++;} }
  size_t best=(size_t)-1; unsigned char*bz=0;
  for(int i=0;i<nc;i++){ unsigned char*z; size_t l=pack_with(cand[i],in,m,&z); if(l<best){best=l;tag=cand[i];free(bz);bz=z;} else free(z); }
  if(m<n){ free(bz); best=pack_with(tag,in,n,&bz); }
  uint64_t L=best,N=n; bput1(o,(unsigned char)tag); bput(o,&N,8); bput(o,&L,8); bput(o,bz,best); free(bz); }
static unsigned char* get_section(const unsigned char**p,size_t*n){
  unsigned char tag=**p; uint64_t N,L; memcpy(&N,*p+1,8); memcpy(&L,*p+9,8); const unsigned char*z=*p+17; *p=z+L; *n=N;
  unsigned char*out=malloc(N+128);
  if(tag=='Z'){ ZSTD_DCtx*d=ZSTD_createDCtx(); ZSTD_DCtx_setParameter(d,ZSTD_d_windowLogMax,27); ZSTD_decompressDCtx(d,out,N,z,L); ZSTD_freeDCtx(d); }
  else ff_unpack(z,L,out,NTH);
  return out; }
/* ---- ROUTE: facts from the first 64 KB ---- */
static int route_of(const unsigned char*in,size_t n){
  size_t m=n<65536?n:65536; int lines=0,brace=0,logl=0; size_t dig=0;
  for(size_t i=0;i<m;){ size_t j=i; int sp=0; while(j<m&&in[j]!='\n'){ sp+=in[j]==' '; dig+=DIG[in[j]]; j++; }
    if(j>i){ lines++; brace+=in[i]=='{'; logl+=sp>=4; } i=j+1; }
  int jsonl = lines>0 && brace*10>=lines*9, loglike = lines>0 && logl*10>=lines*8 && dig*10>=m;
  return L_ROUTE(jsonl | loglike<<1); }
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
  put_section(o,cnt.b,cnt.n,0); for(int f=0;f<=KF;f++) put_section(o,col[f].b?col[f].b:(unsigned char*)"",col[f].n,f==KF);
  free(cnt.b); for(int f=0;f<=KF;f++) free(col[f].b); }
static size_t log_dec(const unsigned char*p,unsigned char*out){
  unsigned char endnl=*p++; size_t nc; unsigned char*cnt=get_section(&p,&nc); unsigned char*col[KF+1]; size_t cn[KF+1],cp[KF+1];
  for(int f=0;f<=KF;f++){ col[f]=get_section(&p,&cn[f]); cp[f]=0; }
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
  put_section(o,tx.b,tx.n,1); put_section(o,fb.b,fb.n,0); free(tx.b); free(fb.b); for(int k=0;k<F->nf;k++) free(F->v[k]); free(F); }
static size_t json_dec(const unsigned char*p,unsigned char*out){
  size_t tn,fn; unsigned char*tx=get_section(&p,&tn); unsigned char*fb=get_section(&p,&fn);
  uint32_t nf; memcpy(&nf,fb,4); uint64_t cnt[MF]; const unsigned char*base[MF]; size_t cur[MF]; size_t off=4+8*(size_t)nf;
  for(uint32_t k=0;k<nf;k++){ memcpy(&cnt[k],fb+4+8*k,8); base[k]=fb+off; off+=4*cnt[k]; cur[k]=0; }
  Flds*F=calloc(1,sizeof(Flds)); Trk t={0,0,0,0}; size_t o=0;
  for(size_t i=0;i<tn;i++){ unsigned char c=tx[i];
    if(c==2){ c=tx[++i]; out[o++]=c; trk(&t,c); continue; }
    if(c==1){ int k=fid(F,t.key); uint64_t m=cnt[k]; size_t q=cur[k]++;
      uint32_t ov=(uint32_t)base[k][q]<<24|(uint32_t)base[k][m+q]<<16|(uint32_t)base[k][2*m+q]<<8|base[k][3*m+q];
      uint32_t u=L_UNORD32(ov); float f; memcpy(&f,&u,4); char r[48]; int L=short_repr((double)f,r); memcpy(out+o,r,L); o+=L; continue; }
    out[o++]=c; trk(&t,c); }
  free(F); return o; }
int main(int argc,char**argv){
  if(argc<4){fprintf(stderr,"fluidlog c|d IN OUT\n");return 1;}
  ff_init(); for(int c=0;c<256;c++) DIG[c]=(unsigned char)L_ISDIG(c);
  NTH=getenv("THREADS")?atoi(getenv("THREADS")):(int)sysconf(_SC_NPROCESSORS_ONLN);
  FILE*f=fopen(argv[2],"rb"); if(!f){perror(argv[2]);return 1;} fseek(f,0,SEEK_END); size_t n=ftell(f); fseek(f,0,SEEK_SET);
  unsigned char*in=malloc(n+64); if(fread(in,1,n,f)!=n) return 1; fclose(f); FILE*g=fopen(argv[3],"wb");
  if(argv[1][0]=='c'){ Buf o={0}; int mode=route_of(in,n); uint64_t N=n; bput(&o,"FLG1",4); bput1(&o,(unsigned char)mode); bput(&o,&N,8);
    if(mode==0) json_enc(in,n,&o); else if(mode==1) log_enc(in,n,&o); else put_section(&o,in,n,1);
    fwrite(o.b,1,o.n,g); fclose(g); fprintf(stderr,"mode %s in %zu out %zu\n",mode==0?"JSON":mode==1?"LOG":"TEXT",n,o.n); }
  else { int mode=in[4]; uint64_t N; memcpy(&N,in+5,8); unsigned char*out=malloc(N+256); const unsigned char*p=in+13; size_t on;
    if(mode==0) on=json_dec(p,out); else if(mode==1) on=log_dec(p,out); else { size_t k; unsigned char*t=get_section(&p,&k); memcpy(out,t,k); on=k; }
    fwrite(out,1,on,g); fclose(g); if(on!=N){fprintf(stderr,"size mismatch\n");return 1;} }
  return 0; }
