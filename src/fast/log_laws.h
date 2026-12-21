/* log_laws.h - every expression is machine-authored by integer program synthesis, verbatim. Build with -fwrapv. */
#ifndef LOG_LAWS_H_
#define LOG_LAWS_H_
#include <stdint.h>
static inline int32_t L_ISDIG_f(int32_t x) { return (((x - 48) >> 31) - ((x - (10 + 48)) >> 31)); }
static inline int32_t L_ORD32_f(int32_t x) { return (x ^ (((x) + ((x) >> 31)) - ((x) | -2147483648))); }
static inline int32_t L_UNORD32_f(int32_t x) { return (x ^ (((x) & -2147483648) - (1 + ((x) >> 31)))); }
static inline int32_t L_R_JSON_f(int32_t x) { return (x & 1); }
static inline int32_t L_R_LOG_f(int32_t x) { return ((x >> 1) + (x >> 1)); }
static inline int32_t L_F_SAME_f(int32_t x) { return (x & 1); }
static inline int32_t L_F_DELTA_f(int32_t x) { return ((x >> 1) + (x >> 1)); }
#define L_ISDIG(v) L_ISDIG_f((int32_t)(v))
static inline uint32_t L_ORD32(uint32_t u) { return (uint32_t)L_ORD32_f((int32_t)u); }
static inline uint32_t L_UNORD32(uint32_t u) { return (uint32_t)L_UNORD32_f((int32_t)u); }
/* priority form: the lowest firing lane is the act (the act table is the identity, so it has no law) */
static inline int L_ROUTE(int32_t x) { int32_t m = L_R_JSON_f(x) | L_R_LOG_f(x) | 4; return __builtin_ctz((uint32_t)(m & -m)); }
static inline int L_FIELD(int32_t x) { int32_t m = L_F_SAME_f(x) | L_F_DELTA_f(x) | 4; return __builtin_ctz((uint32_t)(m & -m)); }
#endif
