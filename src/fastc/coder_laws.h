/* coder_laws.h -- every expression copied verbatim from the authoring logs (alive lanes and constant lanes). */
#include <stdint.h>
static inline int32_t L_BUCKET_q0(int32_t x) { (void)x; return (x - (x >> 1)); }
static inline int32_t L_BUCKET_q1(int32_t x) { (void)x; return (2 | (x & (x >> 1))); }
static inline int32_t L_BUCKET_q2(int32_t x) { (void)x; return 3; }
static inline int32_t L_BUCKET_q3(int32_t x) { (void)x; return ((x - (x >> 1)) >> 1); }
static inline int32_t L_BUCKET_1(int32_t x) { (void)x; return (2 ^ (7 + ((x - 31) >> 31))); }
static inline int32_t L_BUCKET_2(int32_t x) { (void)x; return 5; }
static inline int32_t L_BUCKET_3(int32_t x) { (void)x; return (-1 + (7 + ((x - 63) >> 31))); }
static inline int32_t L_BUCKET_4(int32_t x) { (void)x; return 6; }
static inline int32_t L_BUCKET_5(int32_t x) { (void)x; return 6; }
static inline int32_t L_BUCKET_6(int32_t x) { (void)x; return 6; }
static inline int32_t L_BUCKET_7(int32_t x) { (void)x; return (7 + ((x - 127) >> 31)); }
static inline int32_t L_BUCKET_8(int32_t x) { (void)x; return 7; }
static inline int32_t L_BUCKET_9(int32_t x) { (void)x; return 7; }
static inline int32_t L_BUCKET_10(int32_t x) { (void)x; return 7; }
static inline int32_t L_BUCKET_11(int32_t x) { (void)x; return 7; }
static inline int32_t L_BUCKET_12(int32_t x) { (void)x; return 7; }
static inline int32_t L_BUCKET_13(int32_t x) { (void)x; return 7; }
static inline int32_t L_BUCKET_14(int32_t x) { (void)x; return 7; }
static inline int32_t L_BUCKET_15(int32_t x) { (void)x; return (1 + (7 + ((x - 255) >> 31))); }
static inline int32_t L_BASE_a(int32_t x) { (void)x; return (x + (x >> 1)); }
static inline int32_t L_BASE_b(int32_t x) { (void)x; return (x | (7 + ((2 ^ (x + -1)) << 2))); }
static inline int32_t L_BASE_c(int32_t x) { (void)x; return (-1 + ((x & (x + (x - 2))) << 5)); }
static inline int32_t L_CTX(int32_t x) { (void)x; return (2 - ((2 - x) | ((2 - x) >> 31))); }
static inline int32_t L_UPD0(int32_t x) { (void)x; return (x - ((((x >> 1) >> 1) >> 1) >> 1)); }
static inline int32_t L_MIRROR(int32_t x) { (void)x; return (4096 - x); }
static inline int32_t L_UPD1(int32_t x) { return L_MIRROR(L_UPD0(L_MIRROR(x))); }   /* lane composition */
typedef int32_t (*FCLAW)(int32_t);
static const FCLAW FC_BUCKET_Q[4] = {L_BUCKET_q0, L_BUCKET_q1, L_BUCKET_q2, L_BUCKET_q3};
static const FCLAW FC_BUCKET[16] = {0, L_BUCKET_1, L_BUCKET_2, L_BUCKET_3, L_BUCKET_4, L_BUCKET_5, L_BUCKET_6, L_BUCKET_7, L_BUCKET_8, L_BUCKET_9, L_BUCKET_10, L_BUCKET_11, L_BUCKET_12, L_BUCKET_13, L_BUCKET_14, L_BUCKET_15};
