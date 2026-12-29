/* hive.h -- hive mode for large inputs: one shared word dictionary for the whole file (the hive's memory), then
   bees code blocks in parallel and the queen writes them in order. The tactics are decided by the reasoner laws
   in hive_laws.h: BEES (memory budget -> bees at work) and ADMIT (may a bee take the next block now).
   Input is mapped; a block's pages are released as soon as its bee is done. Format "FLH1":
   [FLH1][u64 n][u32 nb][u32 dl][dict] then nb x ([u64 raw][u32 zlen][zlen bytes]). */
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "hive_laws.h"
#ifndef FC_BIG_DEFINED
#define FC_BIG_DEFINED
static void *fc_big(size_t n){ size_t *p=mmap(0,n+16,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0); if(p==MAP_FAILED) return 0; p[0]=n+16; return p+2; }
static void fc_unbig(void *v){ if(!v) return; size_t *p=(size_t*)v-2; munmap(p,p[0]); }
#endif
#define HIVE_B ((size_t)32 << 20)
typedef struct { const unsigned char *src; size_t sl; unsigned char *dst; size_t zl; int done; off_t off; } Bee;
static int HFD;
static Bee *HB; static int HN, HNEXT, HWRITTEN, HBEES; static pthread_mutex_t HM = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t HC = PTHREAD_COND_INITIALIZER;
static int HDEC;
static int hive_take(void){ pthread_mutex_lock(&HM);
  for(;;){ if(HNEXT>=HN){ pthread_mutex_unlock(&HM); return -1; }
    int lag=HNEXT-HWRITTEN; if(L_ADMIT((lag>31?31:lag)|(HBEES<<5))){ int i=HNEXT++; pthread_mutex_unlock(&HM); return i; }
    pthread_cond_wait(&HC,&HM); } }
static void hive_drop(const void *p, size_t n){ long pg=sysconf(_SC_PAGESIZE); uintptr_t a=((uintptr_t)p+pg-1)&~(uintptr_t)(pg-1), e=((uintptr_t)p+n)&~(uintptr_t)(pg-1); if(e>a) madvise((void*)a,e-a,MADV_DONTNEED); }
static void *hive_bee(void *arg){ (void)arg; int i;
  while((i=hive_take())>=0){ Bee *b=&HB[i];
    if(!HDEC){ unsigned char *src=fc_big(b->sl+64); if(pread(HFD,src,b->sl,b->off)!=(ssize_t)b->sl) abort(); unsigned char *mid=fc_big(b->sl*2+64); size_t ml=enc_chunk(src,b->sl,mid); fc_unbig(src);
      b->dst=fc_big(ml+LIBBSC_HEADER_SIZE+4096); b->zl=(size_t)bsc_compress(mid,b->dst,(int)ml,0,0,LIBBSC_BLOCKSORTER_BWT,2,0); fc_unbig(mid); }
    else { unsigned char *src=fc_big(b->zl+64); if(pread(HFD,src,b->zl,b->off)!=(ssize_t)b->zl) abort(); int bs,ds; bsc_block_info(src,LIBBSC_HEADER_SIZE,&bs,&ds,0); unsigned char *m=fc_big((size_t)ds+64); bsc_decompress(src,bs,m,ds,0); fc_unbig(src);
      b->dst=fc_big(b->sl+128); dec_chunk(m,(size_t)ds,b->dst,b->sl+128); fc_unbig(m); }
    pthread_mutex_lock(&HM); b->done=1; pthread_cond_broadcast(&HC); pthread_mutex_unlock(&HM); }
  return 0; }
static void hive_run(FILE *g, int hdr_written){ (void)hdr_written; pthread_t th[64]; int nt=HBEES<64?HBEES:64; HNEXT=HWRITTEN=0;
  for(int t=0;t<nt;t++) pthread_create(&th[t],0,hive_bee,0);
  for(int i=0;i<HN;i++){ pthread_mutex_lock(&HM); while(!HB[i].done) pthread_cond_wait(&HC,&HM); pthread_mutex_unlock(&HM);
    if(!HDEC){ uint64_t sl=HB[i].sl; uint32_t zl=(uint32_t)HB[i].zl; fwrite(&sl,8,1,g); fwrite(&zl,4,1,g); fwrite(HB[i].dst,1,HB[i].zl,g); }
    else fwrite(HB[i].dst,1,HB[i].sl,g);
    fc_unbig(HB[i].dst); HB[i].dst=0; pthread_mutex_lock(&HM); HWRITTEN=i+1; pthread_cond_broadcast(&HC); pthread_mutex_unlock(&HM); }
  for(int t=0;t<nt;t++) pthread_join(th[t],0); }
static int hive_budget_units(void){ long mb=getenv("MEM_MB")?atol(getenv("MEM_MB")):1024; long u=mb/64; return (int)(u>255?255:u<0?0:u); }
static int hive_c(const char *ip, FILE *g){
  int fd=open(ip,O_RDONLY); struct stat st; if(fd<0||fstat(fd,&st)) return 1; size_t n=(size_t)st.st_size;
  const unsigned char *in=mmap(0,n,PROT_READ,MAP_PRIVATE,fd,0); if(in==MAP_FAILED) return 1;
  unsigned char *dt=malloc(4<<20), *dict=malloc(4<<20); size_t d=build_dict(in,n,dt); uint32_t dl=(uint32_t)bsc_compress(dt,dict,(int)d,0,0,LIBBSC_BLOCKSORTER_BWT,2,0); free(dt);
  hive_drop(in,n);
  HN=0; HB=calloc(n/HIVE_B+4,sizeof(Bee)); size_t p=0;
  while(p<n){ size_t e=p+HIVE_B; if(e>=n) e=n; else while(e<n&&LET[in[e-1]]) e++; HB[HN].off=(off_t)p; HB[HN].sl=e-p; HN++; p=e; }
  munmap((void*)in,n); HFD=fd;
  HDEC=0; HBEES=L_BEES(hive_budget_units());
  uint64_t n64=n; uint32_t nb=(uint32_t)HN; fwrite("FLH1",1,4,g); fwrite(&n64,8,1,g); fwrite(&nb,4,1,g); fwrite(&dl,4,1,g); fwrite(dict,1,dl,g); free(dict);
  hive_run(g,1); fprintf(stderr,"hive in %zu blocks %d bees %d\n",n,HN,HBEES);
  close(fd); free(HB); return 0; }
static int hive_d(const char *ip, FILE *g){
  int fd=open(ip,O_RDONLY); struct stat st; if(fd<0||fstat(fd,&st)) return 1; size_t n=(size_t)st.st_size;
  const unsigned char *in=mmap(0,n,PROT_READ,MAP_PRIVATE,fd,0); if(in==MAP_FAILED) return 1;
  uint64_t n64; uint32_t nb,dl; memcpy(&n64,in+4,8); memcpy(&nb,in+12,4); memcpy(&dl,in+16,4);
  { int bs,ds; bsc_block_info(in+20,LIBBSC_HEADER_SIZE,&bs,&ds,0); unsigned char *dt=malloc((size_t)ds+64); bsc_decompress(in+20,bs,dt,ds,0); load_dict(dt,(size_t)ds); }
  HN=(int)nb; HB=calloc((size_t)nb+1,sizeof(Bee)); size_t p=20+dl;
  for(int i=0;i<HN;i++){ uint64_t sl; uint32_t zl; memcpy(&sl,in+p,8); memcpy(&zl,in+p+8,4); HB[i].off=(off_t)(p+12); HB[i].sl=sl; HB[i].zl=zl; p+=12+zl; }
  munmap((void*)in,n); HFD=fd;
  HDEC=1; HBEES=L_BEES(hive_budget_units()); hive_run(g,0);
  close(fd); free(HB); return 0; }
