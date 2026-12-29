/* hive_laws.h -- the hive's tactical reasoner, machine-authored by integer program synthesis (one law per lane,
   each checked on every case). BEES: memory budget (64 MB units, 0..255) -> bees at work (a bee costs ~2 units).
   ADMIT: x = lag | bees<<5 -> 1 = a bee may take the next block now, 0 = wait (keeps work inside the budget). */
#include <stdint.h>
static inline int32_t L_BEES_0(int32_t x){ return ((x >> 1) - ((x - 2) >> 31)); }
static inline int32_t L_BEES_1(int32_t x){ return (x >> 1); }
static inline int32_t L_BEES(int32_t x){ return x < 16 ? L_BEES_0(x) : x < 24 ? L_BEES_1(x) : 12; }  /* lanes by x>>4, x>>2 */
static int32_t L_ADMIT_1_0(int32_t x){ return ((x | ((x >> 1) | (2 + 7))) - (x | ((x | (x >> 1)) >> 1))); }
static int32_t L_ADMIT_1_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_1_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_1_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_2_0(int32_t x){ return ((0 - (((x >> 1) - 31) >> 1)) + (1 + ((x & (x >> 1)) >> 1))); }
static int32_t L_ADMIT_2_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_2_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_2_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_3_0(int32_t x){ return ((1 | ((x - (x >> 1)) >> 1)) - (((x | (x + 1)) >> 1) >> 1)); }
static int32_t L_ADMIT_3_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_3_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_3_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_4_0(int32_t x){ return ((2 + 31) - ((x >> 1) >> 1)); }
static int32_t L_ADMIT_4_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_4_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_4_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_5_0(int32_t x){ return ((1 + ((x + 7) & (7 << 3))) - (((x & (x + -1)) >> 1) >> 1)); }
static int32_t L_ADMIT_5_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_5_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_5_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_6_0(int32_t x){ return ((2 + 31) - ((x & (x >> 1)) >> 1)); }
static int32_t L_ADMIT_6_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_6_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_6_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_7_0(int32_t x){ return ((2 + 31) - (x & ((x & (x >> 1)) >> 1))); }
static int32_t L_ADMIT_7_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_7_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_7_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_8_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_8_1(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_8_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_8_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_9_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_9_1(int32_t x){ return ((31 | (31 << 4)) - (x | ((x | (x >> 1)) >> 1))); }
static int32_t L_ADMIT_9_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_9_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_10_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_10_1(int32_t x){ return ((-1 + (31 << 3)) - ((x | (x >> 1)) >> 1)); }
static int32_t L_ADMIT_10_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_10_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_11_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_11_1(int32_t x){ return ((-1 + (x & (1 & (x >> 1)))) + (((x & (2 - x)) >> 1) >> 1)); }
static int32_t L_ADMIT_11_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_11_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_12_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_12_1(int32_t x){ return ((31 ^ (31 << 2)) - ((x >> 1) >> 1)); }
static int32_t L_ADMIT_12_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_12_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_13_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_13_1(int32_t x){ return ((1 | (((x + -1) >> 1) >> 1)) - (((x & (x + -1)) >> 1) >> 1)); }
static int32_t L_ADMIT_13_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_13_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_14_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_14_1(int32_t x){ return ((1 - (x & (2 & (x >> 1)))) + (1 & ((x & (x >> 1)) >> 1))); }
static int32_t L_ADMIT_14_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_14_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_15_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_15_1(int32_t x){ return ((31 + 31) - (((x - (x >> 1)) >> 1) >> 1)); }
static int32_t L_ADMIT_15_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_15_3(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_16_0(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_16_1(int32_t x){ (void)x; return 1; }
static int32_t L_ADMIT_16_2(int32_t x){ (void)x; return 0; }
static int32_t L_ADMIT_16_3(int32_t x){ (void)x; return 0; }
typedef int32_t (*HLAW)(int32_t);
static const HLAW ADMIT_LANE[17][4] = { {0,0,0,0}, {L_ADMIT_1_0, L_ADMIT_1_1, L_ADMIT_1_2, L_ADMIT_1_3}, {L_ADMIT_2_0, L_ADMIT_2_1, L_ADMIT_2_2, L_ADMIT_2_3}, {L_ADMIT_3_0, L_ADMIT_3_1, L_ADMIT_3_2, L_ADMIT_3_3}, {L_ADMIT_4_0, L_ADMIT_4_1, L_ADMIT_4_2, L_ADMIT_4_3}, {L_ADMIT_5_0, L_ADMIT_5_1, L_ADMIT_5_2, L_ADMIT_5_3}, {L_ADMIT_6_0, L_ADMIT_6_1, L_ADMIT_6_2, L_ADMIT_6_3}, {L_ADMIT_7_0, L_ADMIT_7_1, L_ADMIT_7_2, L_ADMIT_7_3}, {L_ADMIT_8_0, L_ADMIT_8_1, L_ADMIT_8_2, L_ADMIT_8_3}, {L_ADMIT_9_0, L_ADMIT_9_1, L_ADMIT_9_2, L_ADMIT_9_3}, {L_ADMIT_10_0, L_ADMIT_10_1, L_ADMIT_10_2, L_ADMIT_10_3}, {L_ADMIT_11_0, L_ADMIT_11_1, L_ADMIT_11_2, L_ADMIT_11_3}, {L_ADMIT_12_0, L_ADMIT_12_1, L_ADMIT_12_2, L_ADMIT_12_3}, {L_ADMIT_13_0, L_ADMIT_13_1, L_ADMIT_13_2, L_ADMIT_13_3}, {L_ADMIT_14_0, L_ADMIT_14_1, L_ADMIT_14_2, L_ADMIT_14_3}, {L_ADMIT_15_0, L_ADMIT_15_1, L_ADMIT_15_2, L_ADMIT_15_3}, {L_ADMIT_16_0, L_ADMIT_16_1, L_ADMIT_16_2, L_ADMIT_16_3} };
static inline int32_t L_ADMIT(int32_t x){ int b = x >> 5; if (b > 16) b = 16; if (b < 1) b = 1; return ADMIT_LANE[b][(x & 31) >> 3]((x & 31) | b << 5); }
