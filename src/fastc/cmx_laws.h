/* cmx_laws.h -- the next-bit predictor's laws, machine-authored alive and zero-shot from the truth tables
   of their definitions (no training data), each checked on every case of its domain.
   Lanes: DN16 (16 lanes, one law), MIRROR16, MCAP, GAIN, PCLAMP, SQ_M1 (+ constant lanes SQ_NEG/SQ_POS), ISNL. */
#include <stdint.h>
static inline int32_t L_DN(int32_t x){ return (x - ((((x >> 1) >> 1) >> 1) >> 1)); }          /* counter after a 0 */
static inline int32_t L_MIR16(int32_t x){ return ((~x) + (((2 << 5) << 5) << 5)); }          /* 65535 - x */
static inline int32_t L_UP(int32_t x){ return L_MIR16(L_DN(L_MIR16(x))); }                   /* lane composition */
#define L_MDN L_DN
#define L_MUP L_UP
static inline int32_t L_MCAP(int32_t x){ return ((x + (31 | ((x - 31) >> 31))) - (x | ((x - 31) >> 31))); }
static inline int32_t L_GAIN(int32_t x){ return ((x + x) + (x << 2)); }
static inline int32_t L_PCLAMP(int32_t x){ return (x - ((x + -1) >> 31)); }
static inline int32_t L_SQ_M1(int32_t x){ return (x - ((x + 2047) >> 31)); }
static inline int32_t L_SQCLAMP(int32_t x){ int k = x >> 11; return k < -1 ? -2047 : k > 0 ? 2047 : L_SQ_M1(x); }  /* lanes by x>>11 */
static inline int32_t L_ISNL(int32_t x){ return (((10 - x) >> 31) + (1 + ((x - 10) >> 31))); }
