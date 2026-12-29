/* purec.h -- pure-C backend for FluidFast: the libbsc calls FluidFast uses, served by FluidCompressor's own
   codec (shzx_compress / shzx_decompress from src/fluid_codec.c). No C++, no zstd, no outside compressor.
   Block = [u32 total block bytes][u32 original bytes] + shzx stream. */
#define LOOP_LAW 1
#define SHZX_NO_MAIN 1
#include "fluid_codec.c"
#define LIBBSC_NO_ERROR 0
#define LIBBSC_HEADER_SIZE 8
#define LIBBSC_DEFAULT_LZPHASHSIZE 0
#define LIBBSC_DEFAULT_LZPMINLEN 0
#define LIBBSC_BLOCKSORTER_BWT 0
#define LIBBSC_CODER_QLFC_STATIC 1
#define LIBBSC_CODER_QLFC_ADAPTIVE 2
#define LIBBSC_CODER_QLFC_FAST 3
#define LIBBSC_FEATURE_FASTMODE 0
static int bsc_init(int f) { (void)f; static uint8_t o[64]; shzx_compress((const uint8_t *)"warm", 4, o); return 0; }
static int bsc_compress(const unsigned char *in, unsigned char *out, int n, int a, int b, int c, int d, int e) {
  (void)a; (void)b; (void)c; (void)d; (void)e;
  size_t z = shzx_compress(in, (size_t)n, out + 8);
  uint32_t t = (uint32_t)(z + 8), o = (uint32_t)n; memcpy(out, &t, 4); memcpy(out + 4, &o, 4); return (int)t; }
static int bsc_block_info(const unsigned char *in, int h, int *bs, int *ds, int f) {
  (void)h; (void)f; uint32_t t, o; memcpy(&t, in, 4); memcpy(&o, in + 4, 4); *bs = (int)t; *ds = (int)o; return 0; }
static int bsc_decompress(const unsigned char *in, int bs, unsigned char *out, int ds, int f) {
  (void)f; size_t r = shzx_decompress(in + 8, (size_t)bs - 8, out, (size_t)ds); return r == (size_t)ds ? 0 : -1; }
