/* fastc.h -- fast pure-C block coder for FluidFast: BWT (libsais, C) -> move-to-front ranks -> binary arithmetic coder.
   Every coding decision is a law from coder_laws.h: rank class (BUCKET), class base (BASE), context (CTX), and the
   probability update after a 0 or 1 bit (UPD0 / UPD1). Block = [u32 total][u32 n][u32 primary] + stream.
   Exposes the libbsc calls FluidFast uses, so it drops in for libbsc with -DPURE_C_FAST. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "libsais.h"
#include "coder_laws.h"
#include <sys/mman.h>
/* big buffers come straight from the system and go straight back, so peak memory stays at what is in use */
#ifndef FC_BIG_DEFINED
#define FC_BIG_DEFINED
static void *fc_big(size_t n){ size_t *p=mmap(0,n+16,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0); if(p==MAP_FAILED) return 0; p[0]=n+16; return p+2; }
static void fc_unbig(void *v){ if(!v) return; size_t *p=(size_t*)v-2; munmap(p,p[0]); }
#endif
/* allocator the bundled libsais expects (libbsc platform layer), in plain C */
void *bsc_malloc(size_t n) { return malloc(n); }
void *bsc_zero_malloc(size_t n) { return calloc(1, n); }
void bsc_free(void *p) { free(p); }
#define LIBBSC_NO_ERROR 0
#define LIBBSC_HEADER_SIZE 12
#define LIBBSC_DEFAULT_LZPHASHSIZE 0
#define LIBBSC_DEFAULT_LZPMINLEN 0
#define LIBBSC_BLOCKSORTER_BWT 0
#define LIBBSC_CODER_QLFC_STATIC 1
#define LIBBSC_CODER_QLFC_ADAPTIVE 2
#define LIBBSC_CODER_QLFC_FAST 3
#define LIBBSC_FEATURE_FASTMODE 0
static inline int fc_bucket(int r) { return r < 16 ? FC_BUCKET_Q[r >> 2](r) : FC_BUCKET[r >> 4](r); }
static inline int fc_base(int b) { return b < 3 ? L_BASE_a(b) : b < 6 ? L_BASE_b(b) : L_BASE_c(b); }
typedef struct { uint32_t x1, x2, x; uint8_t *p, *e; } FC;
static inline void fc_enc(FC *c, int bit, uint16_t *pr) {
  uint32_t m = c->x1 + (uint32_t)(((uint64_t)(c->x2 - c->x1) * *pr) >> 12);
  if (bit) c->x2 = m; else c->x1 = m + 1;
  *pr = (uint16_t)(bit ? L_UPD1(*pr) : L_UPD0(*pr));
  while (((c->x1 ^ c->x2) & 0xff000000u) == 0) { if (c->p < c->e) *c->p++ = (uint8_t)(c->x2 >> 24); c->x1 <<= 8; c->x2 = (c->x2 << 8) | 255; } }
static inline int fc_dec(FC *c, uint16_t *pr) {
  uint32_t m = c->x1 + (uint32_t)(((uint64_t)(c->x2 - c->x1) * *pr) >> 12);
  int bit = c->x <= m; if (bit) c->x2 = m; else c->x1 = m + 1;
  *pr = (uint16_t)(bit ? L_UPD1(*pr) : L_UPD0(*pr));
  while (((c->x1 ^ c->x2) & 0xff000000u) == 0) { c->x1 <<= 8; c->x2 = (c->x2 << 8) | 255; c->x = (c->x << 8) | (c->p < c->e ? *c->p++ : 0); }
  return bit; }
typedef struct { uint16_t u[4][9], x[9][8]; } FCM;
static void fcm_init(FCM *m) { for (int i = 0; i < 4; i++) for (int j = 0; j < 9; j++) m->u[i][j] = 2048; for (int i = 0; i < 9; i++) for (int j = 0; j < 8; j++) m->x[i][j] = 2048; }
static int bsc_init(int f) { (void)f; return 0; }
static int bsc_compress(const unsigned char *in, unsigned char *out, int n, int a, int b, int c_, int d, int e) {
  (void)a; (void)b; (void)c_; (void)d; (void)e;
  uint8_t *U = fc_big((size_t)n + 1); int32_t *A = fc_big(sizeof(int32_t) * ((size_t)n + 1));
  int32_t prim = n ? libsais_bwt(in, U, A, n, 0, NULL) : 0; fc_unbig(A);
  uint8_t mtf[256]; for (int i = 0; i < 256; i++) mtf[i] = (uint8_t)i;
  FCM m; fcm_init(&m); FC c = {0, 0xffffffffu, 0, out + 12, out + 12 + (size_t)n + (size_t)n / 2 + 64}; int pb = 0;
  for (int i = 0; i < n; i++) {
    int s = U[i], r = 0; while (mtf[r] != s) r++; memmove(mtf + 1, mtf, (size_t)r); mtf[0] = (uint8_t)s;
    int bk = fc_bucket(r), cx = L_CTX(pb);
    for (int k = 0; k < bk; k++) fc_enc(&c, 1, &m.u[cx][k]);
    if (bk < 8) fc_enc(&c, 0, &m.u[cx][bk]);
    int v = r - fc_base(bk); for (int k = bk - 1; k >= 0; k--) fc_enc(&c, (v >> k) & 1, &m.x[bk][k]);
    pb = bk; }
  for (int k = 0; k < 4; k++) { if (c.p < c.e) *c.p++ = (uint8_t)(c.x2 >> 24); c.x2 <<= 8; }
  fc_unbig(U);
  uint32_t t = (uint32_t)(c.p - out), nn = (uint32_t)n, pp = (uint32_t)prim; memcpy(out, &t, 4); memcpy(out + 4, &nn, 4); memcpy(out + 8, &pp, 4);
  return (int)t; }
static int bsc_block_info(const unsigned char *in, int h, int *bs, int *ds, int f) {
  (void)h; (void)f; uint32_t t, o; memcpy(&t, in, 4); memcpy(&o, in + 4, 4); *bs = (int)t; *ds = (int)o; return 0; }
static int bsc_decompress(const unsigned char *in, int bs, unsigned char *out, int ds, int f) {
  (void)f; uint32_t pp; memcpy(&pp, in + 8, 4);
  uint8_t *U = fc_big((size_t)ds + 1); uint8_t mtf[256]; for (int i = 0; i < 256; i++) mtf[i] = (uint8_t)i;
  FCM m; fcm_init(&m); FC c = {0, 0xffffffffu, 0, (uint8_t *)in + 12, (uint8_t *)in + bs}; int pb = 0;
  for (int k = 0; k < 4; k++) c.x = (c.x << 8) | (c.p < c.e ? *c.p++ : 0);
  for (int i = 0; i < ds; i++) {
    int cx = L_CTX(pb), bk = 0; while (bk < 8 && fc_dec(&c, &m.u[cx][bk])) bk++;
    int v = 0; for (int k = bk - 1; k >= 0; k--) v |= fc_dec(&c, &m.x[bk][k]) << k;
    int r = fc_base(bk) + v, s = mtf[r]; memmove(mtf + 1, mtf, (size_t)r); mtf[0] = (uint8_t)s; U[i] = (uint8_t)s; pb = bk; }
  int32_t *A = fc_big(sizeof(int32_t) * ((size_t)ds + 1));
  int rc = ds ? libsais_unbwt(U, out, A, ds, NULL, (int32_t)pp) : 0; fc_unbig(A); fc_unbig(U); return rc; }
