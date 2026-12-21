/* fast_laws.h - every expression is machine-authored by integer program synthesis, verbatim. Build with -fwrapv. */
#ifndef FAST_LAWS_H_
#define FAST_LAWS_H_
#include <stdint.h>
static inline int32_t L_ISLET_f(int32_t x) { return (((26 + (97 | (-x))) >> 31) - ((26 + (32 | (-x))) >> 31)); }
static inline int32_t L_ISUP_f(int32_t x) { return (((x - 65) >> 31) - ((x - (26 + 65)) >> 31)); }
static inline int32_t L_TOLOW_f(int32_t x) { return ((x + 32) - (x & 32)); }
static inline int32_t L_TOUP_f(int32_t x) { return (x - (x & 32)); }
static inline int32_t L_ESC_f(int32_t x) { return (1 + ((x - 1) >> 31)); }
static inline int32_t L_ONEB_f(int32_t x) { return (0 - ((x - 25) >> 31)); }
static inline int32_t L_PFX_f(int32_t x) { return (x >> 8); }
static inline int32_t L_SND_f(int32_t x) { return (x & 255); }
static inline int32_t L_S_PLAIN_f(int32_t x) { return (1 - (1 & (x >> 3))); }
static inline int32_t L_S_CAP_f(int32_t x) { return ((x - (x & 28)) - (x & (0 - (x | 2)))); }
static inline int32_t L_S_ALL_f(int32_t x) { return (x & (4 & (x >> 2))); }
static inline int32_t L_D_LIT_f(int32_t x) { return (0 - ((x - 1) >> 31)); }
static inline int32_t L_D_CAP_f(int32_t x) { return ((x & ((x - 2) >> 31)) + (x & ((x - 2) >> 31))); }
static inline int32_t L_D_ALL_f(int32_t x) { return ((4 & ((1 - x) >> 31)) - (4 & (0 - ((x + 29) >> 5)))); }
static inline int32_t L_D_ESC_f(int32_t x) { return ((8 & (x - ((x + 29) >> 3))) - (8 & (x - ((x + 28) >> 3)))); }
static inline int32_t L_D_ONE_f(int32_t x) { return ((16 - (16 & (x >> 1))) - (x & (16 & (28 - x)))); }
static inline int32_t L_D_ACT_f(int32_t x) { return ((((2 - x)) - (((2 - x)) & 3)) + (x + (x - ((1 & ((x) >> 1)) - ((4 - (x)) >> 31))))); }
#define L_ISLET(v) L_ISLET_f((int32_t)(v))
#define L_ISUP(v) L_ISUP_f((int32_t)(v))
#define L_TOLOW(v) L_TOLOW_f((int32_t)(v))
#define L_TOUP(v) L_TOUP_f((int32_t)(v))
#define L_ESC(v) L_ESC_f((int32_t)(v))
#define L_ONEB(v) L_ONEB_f((int32_t)(v))
#define L_PFX(v) L_PFX_f((int32_t)(v))
#define L_SND(v) L_SND_f((int32_t)(v))
/* priority form: lanes fire bits, the top bit is always set, the lowest set bit picks the act */
static inline int32_t L_SHAPE(int32_t w) { int32_t m = L_S_PLAIN_f(w) | L_S_CAP_f(w) | L_S_ALL_f(w) | 8; return __builtin_ctz((uint32_t)(m & -m)); }
static inline int32_t L_DACT(int32_t k) { int32_t m = L_D_LIT_f(k) | L_D_CAP_f(k) | L_D_ALL_f(k) | L_D_ESC_f(k) | L_D_ONE_f(k) | 32; return L_D_ACT_f(__builtin_ctz((uint32_t)(m & -m))); }
#endif
