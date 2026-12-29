/* tslog.h — template/shape stream layout for fluidlog (mode 4).
   Each line is cut on single spaces. Tokens that the SLOT law marks as variables are replaced in the line's
   template by their SHAPE signature; their values go to one stream per (word before, shape). Each stream is coded
   plain, as number deltas, as seconds-of-day deltas (FOLD60 law) or as digit-run columns, whichever is smallest,
   and the whole chunk is packed with xz. Stream order and counts are rebuilt by the decoder from templates and
   template ids, so no stream keys are stored. Machine-authored laws: SLOT, SHAPE (8 range checks), FOLD60. */
#include <lzma.h>

static inline int L_CCLASS(int c);
static inline int L_EQ(int x,int c){ return (1 + ((-(x ^ c)) >> 31)); }          /* machine-authored equality checks */
static inline int L_DELIM(int c){ return L_EQ(c,61)+L_EQ(c,58)+L_EQ(c,40)+L_EQ(c,91) + 2*(L_EQ(c,44)+L_EQ(c,41)+L_EQ(c,93)+L_EQ(c,59)+L_EQ(c,46)); }  /* 1 = : ( [ ; 2 , ) ] ; . */
static void ts_cut(const unsigned char*t,size_t n,int split,size_t*pl,size_t*qs){   /* variable token = literal prefix + core + literal suffix */
  *pl=0; *qs=n; if(!split) return; size_t fd=n,ld=0; for(size_t i=0;i<n;i++) if(L_CCLASS(t[i])==1){ if(fd==n) fd=i; ld=i; }
  for(size_t i=0;i<fd;i++) if(L_DELIM(t[i])==1) *pl=i+1;
  while(*qs>ld+1 && L_DELIM(t[*qs-1])==2) (*qs)--; }
static inline int L_SLOT(int x){ return (1 & (((x ^ 3) - 3) >> 31)); }
static inline int L_FOLD60(int x){ return (x - (((x) >> 6) << 2)); }
static inline int L_CCLASS(int c){                       /* 1 digit, 2 a-f, 3 g-z, 4 A-Z, 0 other */
  int d=1+(((c-48)>>31)|((57-c)>>31)), h=1+(((c-97)>>31)|((102-c)>>31)), l=1+(((c-103)>>31)|((122-c)>>31)), u=1+(((c-65)>>31)|((90-c)>>31));
  return d+2*h+3*l+4*u; }

typedef struct { uint32_t*slot; size_t cap,n; Buf keys; size_t*off; uint32_t*len; size_t ocap; } TMap;
static uint32_t tm_hash(const unsigned char*k,size_t n){ uint32_t h=2166136261u; for(size_t i=0;i<n;i++){ h^=k[i]; h*=16777619u; } return h; }
static uint32_t tm_get(TMap*m,const unsigned char*k,size_t n,int*isnew){
  if(m->n*2>=m->cap){ size_t nc=m->cap?m->cap*2:1024; uint32_t*ns=malloc(nc*4); memset(ns,0xff,nc*4);
    for(size_t i=0;i<m->n;i++){ uint32_t h=tm_hash(m->keys.b+m->off[i],m->len[i])&(nc-1); while(ns[h]!=0xffffffffu) h=(h+1)&(nc-1); ns[h]=(uint32_t)i; }
    free(m->slot); m->slot=ns; m->cap=nc; }
  uint32_t h=tm_hash(k,n)&(m->cap-1);
  while(m->slot[h]!=0xffffffffu){ uint32_t i=m->slot[h]; if(m->len[i]==n && !memcmp(m->keys.b+m->off[i],k,n)){ *isnew=0; return i; } h=(h+1)&(m->cap-1); }
  if(m->n>=m->ocap){ m->ocap=m->ocap?m->ocap*2:1024; m->off=realloc(m->off,m->ocap*sizeof(size_t)); m->len=realloc(m->len,m->ocap*4); }
  m->off[m->n]=m->keys.n; m->len[m->n]=(uint32_t)n; bput(&m->keys,k,n); m->slot[h]=(uint32_t)m->n; *isnew=1; return (uint32_t)m->n++; }
static void tm_free(TMap*m){ free(m->slot); free(m->keys.b); free(m->off); free(m->len); }

static void ts_varint(Buf*o,uint64_t v){ while(v>=128){ bput1(o,(unsigned char)(v|128)); v>>=7; } bput1(o,(unsigned char)v); }
static uint64_t ts_rvar(const unsigned char**p,const unsigned char*e){ uint64_t v=0; int s=0; while(*p<e){ unsigned char c=*(*p)++; v|=(uint64_t)(c&127)<<s; if(!(c&128)) break; s+=7; if(s>63) break; } return v; }
static void ts_dec_i(Buf*o,int64_t v){ char t[24]; int n=snprintf(t,sizeof t,"%lld",(long long)v); bput(o,t,(size_t)n); bput1(o,'\n'); }
static int ts_isvar(const unsigned char*t,size_t n){ int d=0; for(size_t i=0;i<n;i++) d|=L_CCLASS(t[i])==1; return L_SLOT(d); }
static void ts_shape(Buf*o,const unsigned char*t,size_t n){ int prevd=0;
  for(size_t i=0;i<n;i++){ int c=L_CCLASS(t[i]); if(c==1){ if(!prevd) bput1(o,'D'); prevd=1; continue; } prevd=0; bput1(o,c==2?'h':c==3?'l':c==4?'U':t[i]); } }
static int ts_canon(const unsigned char*t,size_t n){ if(n<1||n>15) return 0; if(n>1&&t[0]=='0') return 0; for(size_t i=0;i<n;i++) if(t[i]<'0'||t[i]>'9') return 0; return 1; }
static int64_t ts_num(const unsigned char*t,size_t n){ int64_t v=0; for(size_t i=0;i<n;i++) v=v*10+(t[i]-'0'); return v; }
static size_t ts_est(const Buf*b){ if(b->n<64) return b->n; size_t cap=lzma_stream_buffer_bound(b->n); unsigned char*z=malloc(cap); size_t zp=0;
  if(lzma_easy_buffer_encode(1,LZMA_CHECK_NONE,NULL,b->b,b->n,z,&zp,cap)!=LZMA_OK) zp=b->n; free(z); return zp; }

typedef struct { Buf v; uint32_t cnt; } TStream;
/* one stream's values (each '\n'-terminated) -> mode byte + payload, smallest of the four codings */
static void ts_code_stream(Buf*o,const Buf*v,uint32_t cnt){
  const unsigned char*p=v->b,*e=v->b+v->n; int ok1=1,ok2=1,ok3=1; Buf sk={0}; size_t nr=0;
  for(const unsigned char*q=p;q<e;){ const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); size_t n=(size_t)(z-q);
    if(!ts_canon(q,n)) ok1=0;
    if(!(n==8&&q[2]==':'&&q[5]==':'&&L_CCLASS(q[0])==1&&L_CCLASS(q[1])==1&&L_CCLASS(q[3])==1&&L_CCLASS(q[4])==1&&L_CCLASS(q[6])==1&&L_CCLASS(q[7])==1&&(q[0]-'0')*10+(q[1]-'0')<24&&(q[3]-'0')*10+(q[4]-'0')<60&&(q[6]-'0')*10+(q[7]-'0')<60)) ok2=0;
    if(ok3){ Buf s={0}; size_t r=0; for(size_t i=0;i<n;){ if(L_CCLASS(q[i])==1){ bput1(&s,2); r++; while(i<n&&L_CCLASS(q[i])==1) i++; } else bput1(&s,q[i++]); }
      if(q==p){ sk=s; nr=r; if(r<2) ok3=0; } else { if(s.n!=sk.n||memcmp(s.b,sk.b,s.n)) ok3=0; free(s.b); } }
    q=z+1; }
  Buf best={0}; bput1(&best,0); bput(&best,v->b,v->n); size_t bs=ts_est(&best);
  if(ok1){ Buf c={0}; bput1(&c,1); int64_t pv=0; for(const unsigned char*q=p;q<e;){ const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); int64_t x=ts_num(q,(size_t)(z-q)); ts_dec_i(&c,x-pv); pv=x; q=z+1; }
    size_t s=ts_est(&c); if(s<bs){ free(best.b); best=c; bs=s; } else free(c.b); }
  else if(ok2){ Buf c={0}; bput1(&c,2); int64_t pv=0; for(const unsigned char*q=p;q<e;q+=9){
      int h=(q[0]-'0')*10+(q[1]-'0'), m=(q[3]-'0')*10+(q[4]-'0'), s=(q[6]-'0')*10+(q[7]-'0');
      int64_t x=L_FOLD60(s | L_FOLD60(m | h<<6)<<6); ts_dec_i(&c,x-pv); pv=x; }                 /* seconds of day = FOLD60(s | FOLD60(m | h<<6) << 6) */
    size_t s=ts_est(&c); if(s<bs){ free(best.b); best=c; bs=s; } else free(c.b); }
  if(ok3 && nr>=2 && nr<64){ Buf c={0}; bput1(&c,3); bput(&c,sk.b,sk.n); bput1(&c,'\n');
    for(size_t r=0;r<nr;r++){ Buf col={0}; int canon=1;
      for(const unsigned char*q=p;q<e;){ const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); size_t n=(size_t)(z-q),k=0;
        for(size_t i=0;i<n;){ if(L_CCLASS(q[i])==1){ size_t j=i; while(j<n&&L_CCLASS(q[j])==1) j++; if(k==r){ if(!ts_canon(q+i,j-i)) canon=0; bput(&col,q+i,j-i); bput1(&col,'\n'); } k++; i=j; } else i++; }
        q=z+1; }
      if(canon){ bput1(&c,1); int64_t pv=0; for(const unsigned char*q=col.b,*ce=col.b+col.n;q<ce;){ const unsigned char*z=memchr(q,'\n',(size_t)(ce-q)); int64_t x=ts_num(q,(size_t)(z-q)); ts_dec_i(&c,x-pv); pv=x; q=z+1; } }
      else { bput1(&c,0); bput(&c,col.b,col.n); }
      free(col.b); }
    size_t s=ts_est(&c); if(s<bs){ free(best.b); best=c; bs=s; } else free(c.b); }
  free(sk.b); bput(o,best.b,best.n); free(best.b); (void)cnt; }

/* returns 0 (and writes nothing) when the chunk cannot use this layout */
static int ts_enc(const unsigned char*in,size_t n,Buf*o,int split){
  if(!n || memchr(in,1,n) || memchr(in,2,n) || memchr(in,3,n)) return 0;
  TMap tpl={0}, sm={0}; Buf tids={0}, key={0}, sk={0}; TStream*S=0; size_t sn=0,scap=0; uint64_t nl=0;
  const unsigned char*p=in,*e=in+n; int endnl=in[n-1]=='\n';
  const unsigned char*tk[4096]; size_t tl[4096],tp[4096],tq[4096]; int tv[4096];
  while(p<e){ const unsigned char*le=memchr(p,'\n',(size_t)(e-p)); if(!le) le=e; nl++;
    size_t nt=0; for(const unsigned char*q=p;;){ const unsigned char*s=memchr(q,' ',(size_t)(le-q)); if(!s) s=le; if(nt<4096){ tk[nt]=q; tl[nt]=(size_t)(s-q); tv[nt]=ts_isvar(q,(size_t)(s-q)); if(tv[nt]) ts_cut(q,(size_t)(s-q),split,&tp[nt],&tq[nt]); } nt++; if(s==le) break; q=s+1; }
    if(nt>4096){ tm_free(&tpl); tm_free(&sm); free(tids.b); free(key.b); free(sk.b); for(size_t i=0;i<sn;i++) free(S[i].v.b); free(S); return 0; }
    key.n=0; for(size_t i=0;i<nt;i++){ if(i) bput1(&key,' '); if(tv[i]){ bput(&key,tk[i],tp[i]); bput1(&key,1); ts_shape(&key,tk[i]+tp[i],tq[i]-tp[i]); bput1(&key,3); bput(&key,tk[i]+tq[i],tl[i]-tq[i]); } else bput(&key,tk[i],tl[i]); }
    int nw; uint32_t tid=tm_get(&tpl,key.b?key.b:(unsigned char*)"",key.n,&nw); ts_dec_i(&tids,tid);
    for(size_t i=0;i<nt;i++) if(tv[i]){ sk.n=0; if(i&&!tv[i-1]){ bput1(&sk,'1'); bput(&sk,tk[i-1],tl[i-1]); } else bput1(&sk,'0'); bput1(&sk,2); bput(&sk,tk[i],tp[i]); bput1(&sk,2); ts_shape(&sk,tk[i]+tp[i],tq[i]-tp[i]);
      uint32_t sid=tm_get(&sm,sk.b,sk.n,&nw); if(nw){ if(sn>=scap){ scap=scap?scap*2:256; S=realloc(S,scap*sizeof(TStream)); } memset(&S[sn],0,sizeof(TStream)); sn++; }
      bput(&S[sid].v,tk[i]+tp[i],tq[i]-tp[i]); bput1(&S[sid].v,'\n'); S[sid].cnt++; }
    p=le<e?le+1:e; }
  Buf blob={0}; bput1(&blob,(unsigned char)endnl); ts_varint(&blob,nl); ts_varint(&blob,tpl.n);
  for(size_t i=0;i<tpl.n;i++){ bput(&blob,tpl.keys.b+tpl.off[i],tpl.len[i]); bput1(&blob,'\n'); }
  bput(&blob,tids.b,tids.n);
  if(getenv("TRDBG")){ uint64_t vt=0; for(size_t i=0;i<sn;i++) vt+=S[i].cnt; fprintf(stderr,"TS split=%d lines=%llu tpl=%zu streams=%zu vars=%llu bytes=%zu\n",split,(unsigned long long)nl,tpl.n,sn,(unsigned long long)vt,n); }
  for(size_t i=0;i<sn;i++){ ts_code_stream(&blob,&S[i].v,S[i].cnt); free(S[i].v.b); }
  size_t cap=lzma_stream_buffer_bound(blob.n); unsigned char*z=malloc(cap); size_t zp=0;
  if(getenv("TDBG")) fprintf(stderr,"T  blob %zu\n",blob.n); if(getenv("BLOBDUMP")){ FILE*bf=fopen(getenv("BLOBDUMP"),"wb"); fwrite(blob.b,1,blob.n,bf); fclose(bf); } int okz=lzma_easy_buffer_encode(9|LZMA_PRESET_EXTREME,LZMA_CHECK_NONE,NULL,blob.b,blob.n,z,&zp,cap)==LZMA_OK;
  if(okz){ uint64_t R=blob.n,L=zp; bput(o,&R,8); bput(o,&L,8); bput(o,z,zp); }
  free(z); free(blob.b); tm_free(&tpl); tm_free(&sm); free(tids.b); free(key.b); free(sk.b); free(S); return okz; }

typedef struct { const unsigned char**val; uint32_t*vl; uint32_t cnt,cur; Buf store; } DStream;
static size_t ts_dec(const unsigned char*p,unsigned char*out,size_t outcap){
  uint64_t R,L; memcpy(&R,p,8); memcpy(&L,p+8,8); unsigned char*blob=malloc(R+1); size_t ip=0,op=0; uint64_t mem=UINT64_MAX;
  if(lzma_stream_buffer_decode(&mem,0,NULL,p+16,&ip,L,blob,&op,R)!=LZMA_OK||op!=R){ free(blob); return (size_t)-1; }
  const unsigned char*q=blob,*e=blob+R; int endnl=*q++; uint64_t nl=ts_rvar(&q,e), nt=ts_rvar(&q,e);
  const unsigned char**T=malloc((nt+1)*sizeof*T); size_t*TL=malloc((nt+1)*sizeof*TL);
  for(uint64_t i=0;i<nt;i++){ const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); T[i]=q; TL[i]=(size_t)(z-q); q=z+1; }
  uint32_t*tid=malloc((nl+1)*4); for(uint64_t i=0;i<nl;i++){ const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); tid[i]=(uint32_t)ts_num(q,(size_t)(z-q)); q=z+1; }
  /* walk the lines once to rebuild stream ids (first appearance) and counts */
  TMap sm={0}; Buf sk={0}; DStream*S=0; size_t sn=0,scap=0; uint32_t**lsid=malloc(nt*sizeof*lsid); memset(lsid,0,nt*sizeof*lsid);
  for(uint64_t li=0;li<nl;li++){ uint32_t t=tid[li]; const unsigned char*a=T[t],*ae=T[t]+TL[t];
    if(!lsid[t]){ size_t nph=0; for(const unsigned char*x=a;x<ae;x++) nph+=*x==1; lsid[t]=malloc((nph+1)*4);
      const unsigned char*pt=0; size_t ptl=0; int pv=0; size_t k=0;
      for(const unsigned char*x=a;;){ const unsigned char*s=memchr(x,' ',(size_t)(ae-x)); if(!s) s=ae; size_t n=(size_t)(s-x);
        const unsigned char*u=n?memchr(x,1,n):0;
        if(u){ const unsigned char*w=memchr(u,3,(size_t)(s-u)); sk.n=0; if(pt&&!pv){ bput1(&sk,'1'); bput(&sk,pt,ptl); } else bput1(&sk,'0'); bput1(&sk,2); bput(&sk,x,(size_t)(u-x)); bput1(&sk,2); bput(&sk,u+1,(size_t)(w-u-1));
          int nw; uint32_t sid=tm_get(&sm,sk.b,sk.n,&nw); if(nw){ if(sn>=scap){ scap=scap?scap*2:256; S=realloc(S,scap*sizeof(DStream)); } memset(&S[sn],0,sizeof(DStream)); sn++; }
          lsid[t][k++]=sid; pv=1; } else pv=0;
        pt=x; ptl=n; if(s==ae) break; x=s+1; } }
    size_t nph=0; for(const unsigned char*x=a;x<ae;x++) if(*x==1) S[lsid[t][nph++]].cnt++; }
  /* stream payloads */
  for(size_t si=0;si<sn;si++){ DStream*d=&S[si]; int mode=*q++; d->val=malloc((d->cnt+1)*sizeof*d->val); d->vl=malloc((d->cnt+1)*4); Buf*st=&d->store;
    if(mode==0){ for(uint32_t i=0;i<d->cnt;i++){ const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); d->val[i]=q; d->vl[i]=(uint32_t)(z-q); q=z+1; } continue; }
    size_t*off=malloc((d->cnt+1)*sizeof(size_t));
    if(mode==1||mode==2){ int64_t pv=0; for(uint32_t i=0;i<d->cnt;i++){ const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); int neg=*q=='-'; int64_t dv=ts_num(q+neg,(size_t)(z-q)-neg); pv+=neg?-dv:dv; q=z+1;
        off[i]=st->n; char t[24]; int n=mode==1?snprintf(t,sizeof t,"%lld",(long long)pv):snprintf(t,sizeof t,"%02lld:%02lld:%02lld",(long long)(pv/3600),(long long)(pv/60%60),(long long)(pv%60)); bput(st,t,(size_t)n); d->vl[i]=(uint32_t)n; } }
    else { const unsigned char*z=memchr(q,'\n',(size_t)(e-q)); const unsigned char*s0=q; size_t sl=(size_t)(z-q); q=z+1; size_t nr=0; for(size_t i=0;i<sl;i++) nr+=s0[i]==2;
      Buf*cols=calloc(nr,sizeof(Buf)); size_t**co=calloc(nr,sizeof(size_t*)); uint32_t**cl=calloc(nr,sizeof(uint32_t*));
      for(size_t r=0;r<nr;r++){ int cm=*q++; co[r]=malloc((d->cnt+1)*sizeof(size_t)); cl[r]=malloc((d->cnt+1)*4); int64_t pv=0;
        for(uint32_t i=0;i<d->cnt;i++){ const unsigned char*zz=memchr(q,'\n',(size_t)(e-q)); co[r][i]=cols[r].n;
          if(cm==1){ int neg=*q=='-'; int64_t dv=ts_num(q+neg,(size_t)(zz-q)-neg); pv+=neg?-dv:dv; char t[24]; int n=snprintf(t,sizeof t,"%lld",(long long)pv); bput(&cols[r],t,(size_t)n); cl[r][i]=(uint32_t)n; }
          else { bput(&cols[r],q,(size_t)(zz-q)); cl[r][i]=(uint32_t)(zz-q); } q=zz+1; } }
      for(uint32_t i=0;i<d->cnt;i++){ off[i]=st->n; size_t r=0; for(size_t j=0;j<sl;j++){ if(s0[j]==2){ bput(st,cols[r].b+co[r][i],cl[r][i]); r++; } else bput1(st,s0[j]); } d->vl[i]=(uint32_t)(st->n-off[i]); }
      for(size_t r=0;r<nr;r++){ free(cols[r].b); free(co[r]); free(cl[r]); } free(cols); free(co); free(cl); }
    for(uint32_t i=0;i<d->cnt;i++) d->val[i]=st->b+off[i]; free(off); }
  /* rebuild lines */
  op=0;
  for(uint64_t li=0;li<nl;li++){ uint32_t t=tid[li]; const unsigned char*a=T[t],*ae=T[t]+TL[t]; size_t k=0;
    for(const unsigned char*x=a;;){ const unsigned char*s=memchr(x,' ',(size_t)(ae-x)); if(!s) s=ae; size_t n=(size_t)(s-x);
      const unsigned char*u=n?memchr(x,1,n):0;
      if(u){ const unsigned char*w=memchr(u,3,(size_t)(s-u)); size_t pl=(size_t)(u-x), ql=(size_t)(s-w-1); DStream*d=&S[lsid[t][k++]]; uint32_t c=d->cur++; if(op+pl+d->vl[c]+ql>outcap) break;
        memcpy(out+op,x,pl); op+=pl; memcpy(out+op,d->val[c],d->vl[c]); op+=d->vl[c]; memcpy(out+op,w+1,ql); op+=ql; }
      else { if(op+n>outcap) break; memcpy(out+op,x,n); op+=n; }
      if(s==ae) break; if(op<outcap) out[op++]=' '; x=s+1; }
    if(li+1<nl||endnl){ if(op<outcap) out[op++]='\n'; } }
  for(size_t i=0;i<sn;i++){ free(S[i].val); free(S[i].vl); free(S[i].store.b); } free(S); tm_free(&sm); free(sk.b);
  for(uint64_t i=0;i<nt;i++) free(lsid[i]); free(lsid); free(T); free(TL); free(tid); free(blob); return op; }
