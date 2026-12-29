/* bp_laws.h -- zero-shot bit predictor: state s = n0 | n1<<4. Every value comes from a machine-authored law
   (one per lane, checked on every case); bp_init() fills three 256-entry tables from those laws at start. */
#include <stdint.h>
static inline int32_t w16_UPD0_0(int32_t x){ return (x - ((x - (31 >> 1)) >> 31)); }
static inline int32_t w16_UPD0_1(int32_t x){ return (x - ((x - 31) >> 31)); }
static inline int32_t w16_UPD0_2(int32_t x){ return ((x + (1 + 2)) - ((((x - (x >> 1)) >> 1) >> 1) >> 1)); }
static inline int32_t w16_UPD0_5(int32_t x){ return ((x + (2 - (7 << 2))) - ((((x - (x >> 1)) >> 1) >> 1) >> 1)); }
static inline int32_t w16_UPD0_6(int32_t x){ return ((x + (-1 + (7 - 31))) - ((((x - (x >> 1)) >> 1) >> 1) >> 1)); }
static inline int32_t w2_PROB2_0(int32_t x){ return (((2 << 5) << 5) - ((x << 5) << 5)); }
static inline int32_t w2_PROB2_1(int32_t x){ return ((x + ((2 - x) | (7 + 31))) ^ (2 + (((x ^ 7) << 2) << 5))); }
static inline int32_t w2_PROB2_10(int32_t x){ return ((x ^ ((x ^ 1) << 2)) + ((x << 3) ^ ((x + 7) << 5))); }
static inline int32_t w2_PROB2_102(int32_t x){ return (((x | (x + 31)) << 3) + (x & (2 + (7 - (x << 5))))); }
static inline int32_t w2_PROB2_103(int32_t x){ return (((x + (x >> 1)) << 2) ^ ((x | (x - 31)) << 2)); }
static inline int32_t w2_PROB2_104(int32_t x){ return ((0 - (x | (0 - (x << 4)))) ^ (1 + ((2 | (x + 7)) << 2))); }
static inline int32_t w2_PROB2_105(int32_t x){ return ((x + ((x << 4) - (31 << 2))) - (x | (2 + (x | (2 - x))))); }
static inline int32_t w2_PROB2_106(int32_t x){ return (((x + x) ^ (-1 + (x << 5))) - (x | (7 + ((31 << 2) << 5)))); }
static inline int32_t w2_PROB2_107(int32_t x){ return (((x & (x << 2)) << 5) ^ (((x ^ 7) << 1) - x)); }
static inline int32_t w2_PROB2_108(int32_t x){ return ((x ^ (x | (2 - (x << 2)))) + (x ^ (7 + ((x + -1) << 4)))); }
static inline int32_t w2_PROB2_109(int32_t x){ return ((x ^ (2 - ((x ^ 31) << 2))) - (x + (x ^ ((2 - x) << 4)))); }
static inline int32_t w2_PROB2_11(int32_t x){ return ((x + ((2 ^ (x + -1)) << 5)) + (x - ((x ^ (x + -1)) << 2))); }
static inline int32_t w2_PROB2_110(int32_t x){ return (((31 - (x | 1)) << 3) + (x + (x ^ ((x << 4) - 2)))); }
static inline int32_t w2_PROB2_111(int32_t x){ return ((x & ((x + 1) << 2)) ^ (2 + ((x + 31) << 3))); }
static inline int32_t w2_PROB2_112(int32_t x){ return (((x + 31) ^ (1 + 7)) ^ ((x | (31 << 4)) << 3)); }
static inline int32_t w2_PROB2_113(int32_t x){ return ((x - (31 | ((2 - x) << 4))) + (x | (2 - ((x + 31) << 1)))); }
static inline int32_t w2_PROB2_114(int32_t x){ return ((31 ^ ((7 ^ (x - 31)) << 4)) + ((x ^ (2 - (x ^ 7))) << 1)); }
static inline int32_t w2_PROB2_115(int32_t x){ return (((2 + (31 - x)) << 1) + (x ^ ((7 | (x - 31)) << 4))); }
static inline int32_t w2_PROB2_116(int32_t x){ return ((x ^ ((2 ^ (x + -1)) << 4)) - (x + (((x ^ 7) << 2) - 2))); }
static inline int32_t w2_PROB2_117(int32_t x){ return ((x ^ (((x & 31) << 4) - 7)) - (x ^ (0 - (x + (x << 3))))); }
static inline int32_t w2_PROB2_118(int32_t x){ return ((7 ^ ((x & 31) << 2)) ^ (x + (x ^ ((x + -1) << 3)))); }
static inline int32_t w2_PROB2_119(int32_t x){ return ((x + (x ^ ((x - 7) << 3))) - (x & (2 + ((x << 5) - x)))); }
static inline int32_t w2_PROB2_120(int32_t x){ return ((31 | (-1 + (x << 3))) ^ (x + (31 + (x | (x << 3))))); }
static inline int32_t w2_PROB2_121(int32_t x){ return ((x & (31 ^ (x - (x ^ 1)))) - (1 - ((x << 2) ^ (x << 4)))); }
static inline int32_t w2_PROB2_122(int32_t x){ return (((x ^ ((x << 2) - 2)) << 3) + (x + (1 - (31 | ((x << 4) - x))))); }
static inline int32_t w2_PROB2_123(int32_t x){ return ((x - (x ^ ((31 << 5) - 31))) + (x ^ ((7 | (x - 31)) << 4))); }
static inline int32_t w2_PROB2_126(int32_t x){ return ((x + ((2 + (7 - x)) << 3)) ^ (x - (1 | (x ^ (x << 4))))); }
static inline int32_t w2_PROB2_127(int32_t x){ return ((x ^ ((x - 7) << 3)) + ((x - 31) ^ (2 + 31))); }
static inline int32_t w2_PROB2_16(int32_t x){ return ((x + ((x ^ (1 - (x << 3))) << 2)) ^ (1 + ((x + (-1 - (x << 3))) << 4))); }
static inline int32_t w2_PROB2_17(int32_t x){ return (((1 | (31 ^ (2 - x))) << 2) + (x + (x ^ ((1 + (x ^ 31)) << 5)))); }
static inline int32_t w2_PROB2_18(int32_t x){ return ((x ^ (x + (31 ^ (x << 4)))) ^ (1 + (((x << 2) - 31) << 4))); }
static inline int32_t w2_PROB2_19(int32_t x){ return ((x | (1 - (x + 31))) ^ (31 - ((x + 31) << 4))); }
static inline int32_t w2_PROB2_20(int32_t x){ return ((2 + (2 ^ (x + 1))) ^ (31 + ((x ^ 31) << 4))); }
static inline int32_t w2_PROB2_21(int32_t x){ return ((x + (31 ^ (x << 4))) + (x & (x + (x + x)))); }
static inline int32_t w2_PROB2_24(int32_t x){ return ((x + (x + ((-1 + (x << 2)) << 4))) + (x + ((x ^ (0 - (x & 1))) << 3))); }
static inline int32_t w2_PROB2_25(int32_t x){ return ((-1 + ((2 ^ (x + -1)) << 4)) ^ (x + ((x + ((x - 31) << 5)) << 2))); }
static inline int32_t w2_PROB2_26(int32_t x){ return (((x ^ (x + -1)) << 5) - ((x - (31 << 3)) << 3)); }
static inline int32_t w2_PROB2_27(int32_t x){ return ((x + ((x ^ (x - 7)) << 3)) ^ (x + (((x + 31) << 4) - 31))); }
static inline int32_t w2_PROB2_28(int32_t x){ return (((x << 2) - (7 + 31)) + ((x | (x + -1)) << 4)); }
static inline int32_t w2_PROB2_29(int32_t x){ return (((x & (x - 31)) << 5) - (x + (31 ^ (1 - (x << 2))))); }
static inline int32_t w2_PROB2_32(int32_t x){ return (((7 + (x & (-x))) << 3) ^ (x + (x + (((x ^ 31) << 5) - 2)))); }
static inline int32_t w2_PROB2_33(int32_t x){ return ((((x + 7) << 5) - (x ^ 1)) - (x + (x ^ ((x | (2 - x)) << 3)))); }
static inline int32_t w2_PROB2_34(int32_t x){ return ((x ^ (((x ^ 7) - 7) << 5)) + ((x - 7) & ((x << 4) - 2))); }
static inline int32_t w2_PROB2_35(int32_t x){ return ((x ^ ((x + 1) << 4)) ^ (x + (x + (1 + (x << 3))))); }
static inline int32_t w2_PROB2_36(int32_t x){ return ((1 - (x + (x << 2))) + ((x | (x + 31)) << 4)); }
static inline int32_t w2_PROB2_37(int32_t x){ return ((x | ((x ^ 1) - x)) - (31 - ((x >> 1) << 5))); }
static inline int32_t w2_PROB2_38(int32_t x){ return ((x - (2 ^ (x - 31))) ^ (1 + ((2 + 31) << 5))); }
static inline int32_t w2_PROB2_39(int32_t x){ return (((2 - 31) << 3) - (x | ((2 - x) << 4))); }
static inline int32_t w2_PROB2_40(int32_t x){ return ((0 - ((7 ^ (x + 31)) << 5)) ^ (1 - (31 ^ ((x - 7) << 3)))); }
static inline int32_t w2_PROB2_41(int32_t x){ return ((x - ((7 ^ (2 - x)) << 5)) ^ ((x << 3) + (x ^ (2 - x)))); }
static inline int32_t w2_PROB2_42(int32_t x){ return ((x | (1 + ((x ^ 31) << 5))) - (x ^ (x + (x + (x + 1))))); }
static inline int32_t w2_PROB2_43(int32_t x){ return ((x + (x ^ ((x & 31) << 5))) ^ (x + (1 + (2 + (x << 4))))); }
static inline int32_t w2_PROB2_44(int32_t x){ return ((x + (x ^ ((x + 1) << 5))) + (x - (7 ^ (x + (x << 4))))); }
static inline int32_t w2_PROB2_45(int32_t x){ return ((x ^ ((x + 1) << 4)) - (2 + ((x & 31) << 2))); }
static inline int32_t w2_PROB2_46(int32_t x){ return ((x + (1 ^ (x + (2 ^ 7)))) ^ (x + (7 + (x | (31 << 5))))); }
static inline int32_t w2_PROB2_47(int32_t x){ return ((x + ((x + 31) << 3)) - (31 ^ (x - (x | 1)))); }
static inline int32_t w2_PROB2_48(int32_t x){ return ((x + ((x + 31) & (1 - 7))) ^ (1 - ((x ^ (-1 << 4)) << 5))); }
static inline int32_t w2_PROB2_49(int32_t x){ return ((x + ((1 ^ (7 - x)) << 5)) ^ (x - ((x | (x - 7)) << 1))); }
static inline int32_t w2_PROB2_50(int32_t x){ return ((x | ((x + (31 << 4)) << 2)) - (x - (x ^ (0 - (x & 1))))); }
static inline int32_t w2_PROB2_51(int32_t x){ return ((0 - (x | ((x - 31) << 4))) - (x + (x ^ (2 - (x << 5))))); }
static inline int32_t w2_PROB2_52(int32_t x){ return ((1 | ((x ^ 7) - 31)) ^ (31 + ((x + 2) << 4))); }
static inline int32_t w2_PROB2_53(int32_t x){ return ((x + (x & (x - (x ^ 1)))) + (x + ((x - (7 << 2)) << 4))); }
static inline int32_t w2_PROB2_56(int32_t x){ return ((1 - ((2 ^ (2 - x)) << 5)) ^ (2 + ((x + 1) | (x + 31)))); }
static inline int32_t w2_PROB2_57(int32_t x){ return ((x ^ (x + ((x ^ 7) << 5))) + (1 + (31 ^ ((2 - x) << 3)))); }
static inline int32_t w2_PROB2_58(int32_t x){ return ((x + ((x + (1 ^ 31)) << 4)) - (x ^ (31 ^ (x - (x | 1))))); }
static inline int32_t w2_PROB2_59(int32_t x){ return ((x - (x ^ (7 + (x << 4)))) ^ (x | (1 + ((2 - x) << 5)))); }
static inline int32_t w2_PROB2_60(int32_t x){ return (((x >> 1) << 5) - (x & (1 - (x << 4)))); }
static inline int32_t w2_PROB2_61(int32_t x){ return (((x ^ (31 << 4)) << 2) ^ (x + ((x - 2) & (2 - x)))); }
static inline int32_t w2_PROB2_62(int32_t x){ return ((x - ((31 + (x ^ 7)) << 2)) + (x ^ ((2 ^ (x + -1)) << 4))); }
static inline int32_t w2_PROB2_63(int32_t x){ return (((x ^ (x - 31)) << 5) + (x + (x + (x - (7 + 31))))); }
static inline int32_t w2_PROB2_64(int32_t x){ return ((x | ((x - (2 + 7)) << 5)) ^ ((7 ^ 31) | ((x + -1) << 2))); }
static inline int32_t w2_PROB2_65(int32_t x){ return ((x | ((31 ^ (x + 31)) << 4)) - (x + ((x + 1) ^ (2 - x)))); }
static inline int32_t w2_PROB2_66(int32_t x){ return ((x | (31 + ((x | 31) << 3))) - (1 - ((x ^ (x + 31)) << 5))); }
static inline int32_t w2_PROB2_67(int32_t x){ return ((7 + ((x ^ 31) << 4)) - (x + (x & ((x + 1) << 4)))); }
static inline int32_t w2_PROB2_68(int32_t x){ return (((1 << 4) - x) - (x | (0 - (x << 4)))); }
static inline int32_t w2_PROB2_69(int32_t x){ return ((x + ((x << 3) ^ (31 << 4))) ^ (x + ((2 - x) & (31 << 2)))); }
static inline int32_t w2_PROB2_72(int32_t x){ return ((x - (x ^ (7 - (x << 5)))) ^ (2 + (((31 << 5) - 7) << 3))); }
static inline int32_t w2_PROB2_73(int32_t x){ return ((x + (x ^ ((x + 31) << 4))) - (x ^ (7 ^ (x - (x ^ 1))))); }
static inline int32_t w2_PROB2_74(int32_t x){ return (((7 << 4) - (x & 31)) ^ (x + (x + (31 ^ (x << 4))))); }
static inline int32_t w2_PROB2_75(int32_t x){ return ((1 + (31 ^ (x << 4))) - (x & ((x << 2) << 5))); }
static inline int32_t w2_PROB2_76(int32_t x){ return ((x + (7 ^ (x + x))) ^ (31 + (31 + (x << 4)))); }
static inline int32_t w2_PROB2_77(int32_t x){ return ((x + (7 + (x | (31 << 2)))) + (x | (x + ((x + 2) << 3)))); }
static inline int32_t w2_PROB2_78(int32_t x){ return (((x - (2 + 31)) << 4) ^ (((x - 31) << 2) - x)); }
static inline int32_t w2_PROB2_79(int32_t x){ return ((((x & 31) << 1) << 5) ^ (x + (2 ^ (x + (x - 7))))); }
static inline int32_t w2_PROB2_8(int32_t x){ return ((((x | 1) << 5) << 5) - (((x - 2) << 5) << 5)); }
static inline int32_t w2_PROB2_80(int32_t x){ return ((x + (-1 + ((7 << 4) << 5))) - (x ^ (1 - (7 & (x + -1))))); }
static inline int32_t w2_PROB2_81(int32_t x){ return ((x + (31 ^ ((x ^ 31) << 4))) ^ (x + ((x - 7) | (2 - x)))); }
static inline int32_t w2_PROB2_82(int32_t x){ return ((x + (x | (x + 31))) ^ (x + (x ^ ((x + 7) << 4)))); }
static inline int32_t w2_PROB2_83(int32_t x){ return ((x + (x | ((x - 31) << 4))) + (x + (31 - (31 ^ (x - 7))))); }
static inline int32_t w2_PROB2_84(int32_t x){ return ((x ^ (-1 + (x << 4))) ^ ((31 & (x + x)) << 5)); }
static inline int32_t w2_PROB2_85(int32_t x){ return (((2 ^ (31 + 31)) << 5) + (x & (x + (x ^ (x << 5))))); }
static inline int32_t w2_PROB2_86(int32_t x){ return (((x + 2) & (x + 7)) + (x + (x | (31 + (x << 3))))); }
static inline int32_t w2_PROB2_87(int32_t x){ return ((1 | (7 + (x ^ 31))) + (x | (31 | ((x + 1) << 3)))); }
static inline int32_t w2_PROB2_88(int32_t x){ return ((x - ((x | (x + 31)) << 4)) ^ (31 + (31 + (7 ^ (-x))))); }
static inline int32_t w2_PROB2_89(int32_t x){ return ((x - ((x | (2 - x)) << 4)) - (x ^ ((x << 4) ^ (-1 << 2)))); }
static inline int32_t w2_PROB2_9(int32_t x){ return (((31 << 3) & (x - (x | 1))) + ((x + ((x ^ 1) << 4)) << 2)); }
static inline int32_t w2_PROB2_90(int32_t x){ return ((x - (x ^ (1 - (x << 5)))) - ((x << 4) + (x | 31))); }
static inline int32_t w2_PROB2_91(int32_t x){ return ((x ^ (1 + ((x - 31) << 4))) - (7 | (31 + (31 - x)))); }
static inline int32_t w2_PROB2_92(int32_t x){ return ((31 + ((7 - x) << 4)) ^ ((7 << 2) - (31 << 5))); }
static inline int32_t w2_PROB2_93(int32_t x){ return ((x + (31 - (x ^ (x << 4)))) ^ (x + ((2 ^ (2 - x)) << 2))); }
static inline int32_t w2_PROB2_94(int32_t x){ return ((x + (2 ^ (x + 7))) ^ (-1 + ((x + 31) << 3))); }
static inline int32_t w2_PROB2_95(int32_t x){ return (((x ^ (x + 7)) << 4) - ((x + 1) & (x + 31))); }
static inline int32_t w2_PROB2_96(int32_t x){ return ((x + ((x ^ 7) << 2)) ^ (x + (x | ((x << 4) - 2)))); }
static inline int32_t w2_PROB2_97(int32_t x){ return ((7 ^ (x + (x + 31))) ^ (x + (31 ^ ((x + 1) << 4)))); }
static inline int32_t w2_PROB2_98(int32_t x){ return ((31 | (x - (x << 4))) ^ (((x & 7) << 3) - x)); }
static inline int32_t w2_PROB2_99(int32_t x){ return ((((2 ^ 7) << 4) << 5) + (x & (7 - (x ^ (x - 7))))); }
static inline int32_t w4_PROB_1(int32_t x){ return (((1 - (x << 2)) ^ (7 + (x >> 1))) - (31 - ((x ^ ((x ^ 2) << 2)) << 4))); }
static inline int32_t w4_PROB_11(int32_t x){ return ((2 ^ (((x ^ 7) << 5) - x)) - ((x << 2) + (x ^ (31 << 4)))); }
static inline int32_t w4_PROB_15(int32_t x){ return ((-1 + (2 ^ (((x ^ 7) << 5) - x))) - (1 ^ ((x << 4) - (x & (x >> 1))))); }
static inline int32_t w4_PROB_2(int32_t x){ return ((1 - (1 ^ (x | (x >> 1)))) + (7 | (((x ^ 7) << 4) - x))); }
static inline int32_t w4_PROB_27(int32_t x){ return (((x - 7) | (((7 << 2) - x) >> 1)) - ((1 - ((31 & (2 - x)) << 4)) << 2)); }
static inline int32_t w4_PROB_3(int32_t x){ return ((1 + ((x ^ 31) << 3)) ^ (0 - (x | (2 - (x >> 1))))); }
static inline int32_t w4_PROB_35(int32_t x){ return (((7 + (x & ((~x) << 2))) << 4) - (7 - ((2 - x) & (1 - (x << 2))))); }
static inline int32_t w4_PROB_50(int32_t x){ return (((x - ((2 + (x & 31)) << 3)) << 4) - (x | (2 - (x ^ (x + (x + x)))))); }
static inline int32_t w4_PROB_6(int32_t x){ return ((x ^ ((x ^ (x + (7 + 7))) << 3)) + (1 ^ ((x << 2) ^ (31 + (x & 1))))); }
static inline int32_t w4_PROB_62(int32_t x){ return ((1 + ((((2 - 31) << 2) - x) << 5)) + ((2 ^ (((x ^ 31) << 5) - x)) << 1)); }
static inline int32_t w4_PROB_7(int32_t x){ return ((1 ^ (7 + ((x ^ 7) << 4))) - (x & ((1 << 2) ^ ((x << 3) - x)))); }
static inline int32_t w4_UPD0_11(int32_t x){ return ((x | (x >> 1)) - (7 ^ (x >> 1))); }
static inline int32_t w4_UPD0_12(int32_t x){ return ((x - 7) - (1 + 7)); }
static inline int32_t w4_UPD0_13(int32_t x){ return ((x - 7) - (1 + 7)); }
static inline int32_t w4_UPD0_14(int32_t x){ return ((x - 7) - (1 + 7)); }
static inline int32_t w4_UPD0_15(int32_t x){ return ((x | (x >> 1)) - ((x ^ 31) >> 1)); }
static inline int32_t w4_UPD0_16(int32_t x){ return ((x - 7) - (1 + 7)); }
static inline int32_t w4_UPD0_17(int32_t x){ return ((x - 7) - (1 + 7)); }
static inline int32_t w4_UPD0_18(int32_t x){ return ((x - 7) - (1 + 7)); }
static inline int32_t w4_UPD0_19(int32_t x){ return ((x - (7 ^ (x & 31))) - (x & (x - (x >> 1)))); }
static inline int32_t w4_UPD0_23(int32_t x){ return ((x + ((7 << 3) - 7)) - (x & (0 - (x >> 1)))); }
static inline int32_t w4_UPD0_27(int32_t x){ return ((x | (x >> 1)) - (7 ^ (x >> 1))); }
static inline int32_t w4_UPD0_28(int32_t x){ return ((x - 31) - (1 << 4)); }
static inline int32_t w4_UPD0_29(int32_t x){ return ((x - 31) - (1 << 4)); }
static inline int32_t w4_UPD0_3(int32_t x){ return ((x | (x >> 1)) - (7 - (x >> 1))); }
static inline int32_t w4_UPD0_30(int32_t x){ return ((x - 31) - (1 << 4)); }
static inline int32_t w4_UPD0_31(int32_t x){ return ((x | (x >> 1)) - ((x ^ 31) >> 1)); }
static inline int32_t w4_UPD0_32(int32_t x){ return ((x - 31) - (1 << 4)); }
static inline int32_t w4_UPD0_33(int32_t x){ return ((x - 31) - (1 << 4)); }
static inline int32_t w4_UPD0_34(int32_t x){ return ((x - 31) - (1 << 4)); }
static inline int32_t w4_UPD0_35(int32_t x){ return ((x + ((-1 << 4) - 31)) - (x & (1 & (x >> 1)))); }
static inline int32_t w4_UPD0_36(int32_t x){ return ((x - 31) - (1 + 31)); }
static inline int32_t w4_UPD0_37(int32_t x){ return ((x - 31) - (1 + 31)); }
static inline int32_t w4_UPD0_38(int32_t x){ return ((x - 31) - (1 + 31)); }
static inline int32_t w4_UPD0_39(int32_t x){ return ((x + ((7 << 4) - 31)) - (x & (0 - (x >> 1)))); }
static inline int32_t w4_UPD0_40(int32_t x){ return ((x - 31) - (1 + 31)); }
static inline int32_t w4_UPD0_41(int32_t x){ return ((x - 31) - (1 + 31)); }
static inline int32_t w4_UPD0_42(int32_t x){ return ((x - 31) - (1 + 31)); }
static inline int32_t w4_UPD0_43(int32_t x){ return ((x + ((7 << 4) - 7)) - (x & (0 - (x >> 1)))); }
static inline int32_t w4_UPD0_44(int32_t x){ return ((x + (2 + 31)) - (7 << 4)); }
static inline int32_t w4_UPD0_45(int32_t x){ return ((x + (2 + 31)) - (7 << 4)); }
static inline int32_t w4_UPD0_46(int32_t x){ return ((x + (2 + 31)) - (7 << 4)); }
static inline int32_t w4_UPD0_47(int32_t x){ return ((x + ((7 << 4) - 31)) - (x & (0 - (x >> 1)))); }
static inline int32_t w4_UPD0_48(int32_t x){ return ((x + (2 + 31)) - (7 << 4)); }
static inline int32_t w4_UPD0_49(int32_t x){ return ((x + (2 + 31)) - (7 << 4)); }
static inline int32_t w4_UPD0_50(int32_t x){ return ((x + (2 + 31)) - (7 << 4)); }
static inline int32_t w4_UPD0_51(int32_t x){ return ((x - (7 ^ (x & 31))) - (x & (x - (x >> 1)))); }
static inline int32_t w4_UPD0_52(int32_t x){ return ((x - 31) - (2 << 5)); }
static inline int32_t w4_UPD0_53(int32_t x){ return ((x - 31) - (2 << 5)); }
static inline int32_t w4_UPD0_54(int32_t x){ return ((x - 31) - (2 << 5)); }
static inline int32_t w4_UPD0_55(int32_t x){ return ((x + ((7 << 3) - 7)) - (x & (0 - (x >> 1)))); }
static inline int32_t w4_UPD0_56(int32_t x){ return ((x - 31) - (2 << 5)); }
static inline int32_t w4_UPD0_57(int32_t x){ return ((x - 31) - (2 << 5)); }
static inline int32_t w4_UPD0_58(int32_t x){ return ((x - 31) - (2 << 5)); }
static inline int32_t w4_UPD0_59(int32_t x){ return ((x | (x >> 1)) - (7 ^ (x >> 1))); }
static inline int32_t w4_UPD0_60(int32_t x){ return ((x + 1) - (7 << 4)); }
static inline int32_t w4_UPD0_61(int32_t x){ return ((x + 1) - (7 << 4)); }
static inline int32_t w4_UPD0_62(int32_t x){ return ((x + 1) - (7 << 4)); }
static inline int32_t w4_UPD0_63(int32_t x){ return ((x | (x >> 1)) - ((x ^ 31) >> 1)); }
static inline int32_t w4_UPD0_7(int32_t x){ return (x - ((x - 31) >> 31)); }
static inline int32_t w4_UPD1_0(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_1(int32_t x){ return ((1 << 4) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_10(int32_t x){ return ((x >> 1) + (2 + 31)); }
static inline int32_t w4_UPD1_11(int32_t x){ return ((x >> 1) + (2 + 31)); }
static inline int32_t w4_UPD1_12(int32_t x){ return ((x + (1 + 31)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_13(int32_t x){ return ((1 + (7 + 31)) + (2 + (x >> 1))); }
static inline int32_t w4_UPD1_14(int32_t x){ return ((x & (7 - 31)) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_15(int32_t x){ return ((x & (7 - 31)) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_16(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_17(int32_t x){ return ((7 << 4) ^ (1 + (x >> 1))); }
static inline int32_t w4_UPD1_18(int32_t x){ return ((7 << 4) ^ (1 + (x >> 1))); }
static inline int32_t w4_UPD1_19(int32_t x){ return ((7 << 4) ^ (1 + (x >> 1))); }
static inline int32_t w4_UPD1_2(int32_t x){ return ((1 << 4) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_20(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_21(int32_t x){ return ((7 << 3) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_22(int32_t x){ return ((7 << 3) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_23(int32_t x){ return ((7 << 3) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_24(int32_t x){ return ((x + (-1 << 4)) ^ (x & (x >> 1))); }
static inline int32_t w4_UPD1_25(int32_t x){ return ((2 << 5) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_26(int32_t x){ return ((2 << 5) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_27(int32_t x){ return ((2 << 5) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_28(int32_t x){ return ((x + (2 << 5)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_29(int32_t x){ return ((2 + (2 << 5)) + (7 + (x >> 1))); }
static inline int32_t w4_UPD1_3(int32_t x){ return ((x >> 1) - (x | (2 - 31))); }
static inline int32_t w4_UPD1_30(int32_t x){ return ((2 + (2 << 5)) + (7 + (x >> 1))); }
static inline int32_t w4_UPD1_31(int32_t x){ return ((2 + (2 << 5)) + (7 + (x >> 1))); }
static inline int32_t w4_UPD1_32(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_33(int32_t x){ return ((7 << 4) - (31 - (x >> 1))); }
static inline int32_t w4_UPD1_34(int32_t x){ return ((2 + (x | 7)) + (7 & (x >> 1))); }
static inline int32_t w4_UPD1_35(int32_t x){ return ((2 + (x | 7)) + (7 & (x >> 1))); }
static inline int32_t w4_UPD1_36(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_37(int32_t x){ return ((2 + (x | 31)) + (7 & (x >> 1))); }
static inline int32_t w4_UPD1_38(int32_t x){ return ((2 + (x | 7)) + (7 & (x >> 1))); }
static inline int32_t w4_UPD1_39(int32_t x){ return ((2 + (x | 7)) + (7 & (x >> 1))); }
static inline int32_t w4_UPD1_4(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_40(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_41(int32_t x){ return ((7 << 5) ^ (1 + (x >> 1))); }
static inline int32_t w4_UPD1_42(int32_t x){ return ((7 << 5) ^ (1 + (x >> 1))); }
static inline int32_t w4_UPD1_43(int32_t x){ return ((7 << 5) ^ (1 + (x >> 1))); }
static inline int32_t w4_UPD1_44(int32_t x){ return ((x + (1 + 31)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_45(int32_t x){ return ((7 << 4) - (7 - (x >> 1))); }
static inline int32_t w4_UPD1_46(int32_t x){ return ((7 << 4) - (7 - (x >> 1))); }
static inline int32_t w4_UPD1_47(int32_t x){ return ((7 << 4) - (7 - (x >> 1))); }
static inline int32_t w4_UPD1_48(int32_t x){ return ((x & (x >> 1)) ^ (x + ((1 - 7) << 3))); }
static inline int32_t w4_UPD1_49(int32_t x){ return ((7 << 4) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_5(int32_t x){ return ((x >> 1) - (x ^ (7 - x))); }
static inline int32_t w4_UPD1_50(int32_t x){ return ((7 << 4) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_51(int32_t x){ return ((7 << 4) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_52(int32_t x){ return ((x & (x >> 1)) ^ (x ^ (7 << 4))); }
static inline int32_t w4_UPD1_53(int32_t x){ return ((2 ^ (x >> 1)) - (1 - (31 << 2))); }
static inline int32_t w4_UPD1_54(int32_t x){ return ((-1 + (x >> 1)) - (2 - (31 << 2))); }
static inline int32_t w4_UPD1_55(int32_t x){ return ((2 ^ (x >> 1)) - (1 - (31 << 2))); }
static inline int32_t w4_UPD1_56(int32_t x){ return ((x + (7 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_57(int32_t x){ return ((7 + (x >> 1)) - (2 - (31 << 2))); }
static inline int32_t w4_UPD1_58(int32_t x){ return ((7 + (x >> 1)) - (2 - (31 << 2))); }
static inline int32_t w4_UPD1_59(int32_t x){ return ((1 & (x >> 1)) - (1 - (31 << 3))); }
static inline int32_t w4_UPD1_6(int32_t x){ return ((7 ^ 31) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_60(int32_t x){ return ((x + (7 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_61(int32_t x){ return ((1 | (x - 2)) - (1 & (x >> 1))); }
static inline int32_t w4_UPD1_62(int32_t x){ return ((x & (31 << 2)) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_63(int32_t x){ return ((1 & (x >> 1)) - (1 - (31 << 3))); }
static inline int32_t w4_UPD1_7(int32_t x){ return ((7 ^ 31) + (1 + (x >> 1))); }
static inline int32_t w4_UPD1_8(int32_t x){ return ((x + (1 << 4)) - (x & (x >> 1))); }
static inline int32_t w4_UPD1_9(int32_t x){ return ((x >> 1) + (2 + 31)); }
static uint8_t BP_U0T[256], BP_U1T[256]; static uint16_t BP_PT[256];
static void bp_init(void){ for(int s=0;s<256;s++){ switch(s){
    case 0: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_0(s); BP_PT[s]=(uint16_t)w2_PROB2_0(s); break;
    case 1: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_0(s); BP_PT[s]=(uint16_t)w2_PROB2_0(s); break;
    case 2: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_0(s); BP_PT[s]=(uint16_t)w2_PROB2_1(s); break;
    case 3: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_0(s); BP_PT[s]=(uint16_t)w2_PROB2_1(s); break;
    case 4: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_1(s); BP_PT[s]=(uint16_t)w4_PROB_1(s); break;
    case 5: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_1(s); BP_PT[s]=(uint16_t)w4_PROB_1(s); break;
    case 6: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_1(s); BP_PT[s]=(uint16_t)w4_PROB_1(s); break;
    case 7: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_1(s); BP_PT[s]=(uint16_t)w4_PROB_1(s); break;
    case 8: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_2(s); BP_PT[s]=(uint16_t)w4_PROB_2(s); break;
    case 9: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_2(s); BP_PT[s]=(uint16_t)w4_PROB_2(s); break;
    case 10: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_2(s); BP_PT[s]=(uint16_t)w4_PROB_2(s); break;
    case 11: BP_U0T[s]=(uint8_t)w16_UPD0_0(s); BP_U1T[s]=(uint8_t)w4_UPD1_2(s); BP_PT[s]=(uint16_t)w4_PROB_2(s); break;
    case 12: BP_U0T[s]=(uint8_t)w4_UPD0_3(s); BP_U1T[s]=(uint8_t)w4_UPD1_3(s); BP_PT[s]=(uint16_t)w4_PROB_3(s); break;
    case 13: BP_U0T[s]=(uint8_t)w4_UPD0_3(s); BP_U1T[s]=(uint8_t)w4_UPD1_3(s); BP_PT[s]=(uint16_t)w4_PROB_3(s); break;
    case 14: BP_U0T[s]=(uint8_t)w4_UPD0_3(s); BP_U1T[s]=(uint8_t)w4_UPD1_3(s); BP_PT[s]=(uint16_t)w4_PROB_3(s); break;
    case 15: BP_U0T[s]=(uint8_t)w4_UPD0_3(s); BP_U1T[s]=(uint8_t)w4_UPD1_3(s); BP_PT[s]=(uint16_t)w4_PROB_3(s); break;
    case 16: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_4(s); BP_PT[s]=(uint16_t)w2_PROB2_8(s); break;
    case 17: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_4(s); BP_PT[s]=(uint16_t)w2_PROB2_8(s); break;
    case 18: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_4(s); BP_PT[s]=(uint16_t)w2_PROB2_9(s); break;
    case 19: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_4(s); BP_PT[s]=(uint16_t)w2_PROB2_9(s); break;
    case 20: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_5(s); BP_PT[s]=(uint16_t)w2_PROB2_10(s); break;
    case 21: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_5(s); BP_PT[s]=(uint16_t)w2_PROB2_10(s); break;
    case 22: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_5(s); BP_PT[s]=(uint16_t)w2_PROB2_11(s); break;
    case 23: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_5(s); BP_PT[s]=(uint16_t)w2_PROB2_11(s); break;
    case 24: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_6(s); BP_PT[s]=(uint16_t)w4_PROB_6(s); break;
    case 25: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_6(s); BP_PT[s]=(uint16_t)w4_PROB_6(s); break;
    case 26: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_6(s); BP_PT[s]=(uint16_t)w4_PROB_6(s); break;
    case 27: BP_U0T[s]=(uint8_t)w16_UPD0_1(s); BP_U1T[s]=(uint8_t)w4_UPD1_6(s); BP_PT[s]=(uint16_t)w4_PROB_6(s); break;
    case 28: BP_U0T[s]=(uint8_t)w4_UPD0_7(s); BP_U1T[s]=(uint8_t)w4_UPD1_7(s); BP_PT[s]=(uint16_t)w4_PROB_7(s); break;
    case 29: BP_U0T[s]=(uint8_t)w4_UPD0_7(s); BP_U1T[s]=(uint8_t)w4_UPD1_7(s); BP_PT[s]=(uint16_t)w4_PROB_7(s); break;
    case 30: BP_U0T[s]=(uint8_t)w4_UPD0_7(s); BP_U1T[s]=(uint8_t)w4_UPD1_7(s); BP_PT[s]=(uint16_t)w4_PROB_7(s); break;
    case 31: BP_U0T[s]=(uint8_t)w4_UPD0_7(s); BP_U1T[s]=(uint8_t)w4_UPD1_7(s); BP_PT[s]=(uint16_t)w4_PROB_7(s); break;
    case 32: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_8(s); BP_PT[s]=(uint16_t)w2_PROB2_16(s); break;
    case 33: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_8(s); BP_PT[s]=(uint16_t)w2_PROB2_16(s); break;
    case 34: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_8(s); BP_PT[s]=(uint16_t)w2_PROB2_17(s); break;
    case 35: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_8(s); BP_PT[s]=(uint16_t)w2_PROB2_17(s); break;
    case 36: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_9(s); BP_PT[s]=(uint16_t)w2_PROB2_18(s); break;
    case 37: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_9(s); BP_PT[s]=(uint16_t)w2_PROB2_18(s); break;
    case 38: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_9(s); BP_PT[s]=(uint16_t)w2_PROB2_19(s); break;
    case 39: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_9(s); BP_PT[s]=(uint16_t)w2_PROB2_19(s); break;
    case 40: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_10(s); BP_PT[s]=(uint16_t)w2_PROB2_20(s); break;
    case 41: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_10(s); BP_PT[s]=(uint16_t)w2_PROB2_20(s); break;
    case 42: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_10(s); BP_PT[s]=(uint16_t)w2_PROB2_21(s); break;
    case 43: BP_U0T[s]=(uint8_t)w16_UPD0_2(s); BP_U1T[s]=(uint8_t)w4_UPD1_10(s); BP_PT[s]=(uint16_t)w2_PROB2_21(s); break;
    case 44: BP_U0T[s]=(uint8_t)w4_UPD0_11(s); BP_U1T[s]=(uint8_t)w4_UPD1_11(s); BP_PT[s]=(uint16_t)w4_PROB_11(s); break;
    case 45: BP_U0T[s]=(uint8_t)w4_UPD0_11(s); BP_U1T[s]=(uint8_t)w4_UPD1_11(s); BP_PT[s]=(uint16_t)w4_PROB_11(s); break;
    case 46: BP_U0T[s]=(uint8_t)w4_UPD0_11(s); BP_U1T[s]=(uint8_t)w4_UPD1_11(s); BP_PT[s]=(uint16_t)w4_PROB_11(s); break;
    case 47: BP_U0T[s]=(uint8_t)w4_UPD0_11(s); BP_U1T[s]=(uint8_t)w4_UPD1_11(s); BP_PT[s]=(uint16_t)w4_PROB_11(s); break;
    case 48: BP_U0T[s]=(uint8_t)w4_UPD0_12(s); BP_U1T[s]=(uint8_t)w4_UPD1_12(s); BP_PT[s]=(uint16_t)w2_PROB2_24(s); break;
    case 49: BP_U0T[s]=(uint8_t)w4_UPD0_12(s); BP_U1T[s]=(uint8_t)w4_UPD1_12(s); BP_PT[s]=(uint16_t)w2_PROB2_24(s); break;
    case 50: BP_U0T[s]=(uint8_t)w4_UPD0_12(s); BP_U1T[s]=(uint8_t)w4_UPD1_12(s); BP_PT[s]=(uint16_t)w2_PROB2_25(s); break;
    case 51: BP_U0T[s]=(uint8_t)w4_UPD0_12(s); BP_U1T[s]=(uint8_t)w4_UPD1_12(s); BP_PT[s]=(uint16_t)w2_PROB2_25(s); break;
    case 52: BP_U0T[s]=(uint8_t)w4_UPD0_13(s); BP_U1T[s]=(uint8_t)w4_UPD1_13(s); BP_PT[s]=(uint16_t)w2_PROB2_26(s); break;
    case 53: BP_U0T[s]=(uint8_t)w4_UPD0_13(s); BP_U1T[s]=(uint8_t)w4_UPD1_13(s); BP_PT[s]=(uint16_t)w2_PROB2_26(s); break;
    case 54: BP_U0T[s]=(uint8_t)w4_UPD0_13(s); BP_U1T[s]=(uint8_t)w4_UPD1_13(s); BP_PT[s]=(uint16_t)w2_PROB2_27(s); break;
    case 55: BP_U0T[s]=(uint8_t)w4_UPD0_13(s); BP_U1T[s]=(uint8_t)w4_UPD1_13(s); BP_PT[s]=(uint16_t)w2_PROB2_27(s); break;
    case 56: BP_U0T[s]=(uint8_t)w4_UPD0_14(s); BP_U1T[s]=(uint8_t)w4_UPD1_14(s); BP_PT[s]=(uint16_t)w2_PROB2_28(s); break;
    case 57: BP_U0T[s]=(uint8_t)w4_UPD0_14(s); BP_U1T[s]=(uint8_t)w4_UPD1_14(s); BP_PT[s]=(uint16_t)w2_PROB2_28(s); break;
    case 58: BP_U0T[s]=(uint8_t)w4_UPD0_14(s); BP_U1T[s]=(uint8_t)w4_UPD1_14(s); BP_PT[s]=(uint16_t)w2_PROB2_29(s); break;
    case 59: BP_U0T[s]=(uint8_t)w4_UPD0_14(s); BP_U1T[s]=(uint8_t)w4_UPD1_14(s); BP_PT[s]=(uint16_t)w2_PROB2_29(s); break;
    case 60: BP_U0T[s]=(uint8_t)w4_UPD0_15(s); BP_U1T[s]=(uint8_t)w4_UPD1_15(s); BP_PT[s]=(uint16_t)w4_PROB_15(s); break;
    case 61: BP_U0T[s]=(uint8_t)w4_UPD0_15(s); BP_U1T[s]=(uint8_t)w4_UPD1_15(s); BP_PT[s]=(uint16_t)w4_PROB_15(s); break;
    case 62: BP_U0T[s]=(uint8_t)w4_UPD0_15(s); BP_U1T[s]=(uint8_t)w4_UPD1_15(s); BP_PT[s]=(uint16_t)w4_PROB_15(s); break;
    case 63: BP_U0T[s]=(uint8_t)w4_UPD0_15(s); BP_U1T[s]=(uint8_t)w4_UPD1_15(s); BP_PT[s]=(uint16_t)w4_PROB_15(s); break;
    case 64: BP_U0T[s]=(uint8_t)w4_UPD0_16(s); BP_U1T[s]=(uint8_t)w4_UPD1_16(s); BP_PT[s]=(uint16_t)w2_PROB2_32(s); break;
    case 65: BP_U0T[s]=(uint8_t)w4_UPD0_16(s); BP_U1T[s]=(uint8_t)w4_UPD1_16(s); BP_PT[s]=(uint16_t)w2_PROB2_32(s); break;
    case 66: BP_U0T[s]=(uint8_t)w4_UPD0_16(s); BP_U1T[s]=(uint8_t)w4_UPD1_16(s); BP_PT[s]=(uint16_t)w2_PROB2_33(s); break;
    case 67: BP_U0T[s]=(uint8_t)w4_UPD0_16(s); BP_U1T[s]=(uint8_t)w4_UPD1_16(s); BP_PT[s]=(uint16_t)w2_PROB2_33(s); break;
    case 68: BP_U0T[s]=(uint8_t)w4_UPD0_17(s); BP_U1T[s]=(uint8_t)w4_UPD1_17(s); BP_PT[s]=(uint16_t)w2_PROB2_34(s); break;
    case 69: BP_U0T[s]=(uint8_t)w4_UPD0_17(s); BP_U1T[s]=(uint8_t)w4_UPD1_17(s); BP_PT[s]=(uint16_t)w2_PROB2_34(s); break;
    case 70: BP_U0T[s]=(uint8_t)w4_UPD0_17(s); BP_U1T[s]=(uint8_t)w4_UPD1_17(s); BP_PT[s]=(uint16_t)w2_PROB2_35(s); break;
    case 71: BP_U0T[s]=(uint8_t)w4_UPD0_17(s); BP_U1T[s]=(uint8_t)w4_UPD1_17(s); BP_PT[s]=(uint16_t)w2_PROB2_35(s); break;
    case 72: BP_U0T[s]=(uint8_t)w4_UPD0_18(s); BP_U1T[s]=(uint8_t)w4_UPD1_18(s); BP_PT[s]=(uint16_t)w2_PROB2_36(s); break;
    case 73: BP_U0T[s]=(uint8_t)w4_UPD0_18(s); BP_U1T[s]=(uint8_t)w4_UPD1_18(s); BP_PT[s]=(uint16_t)w2_PROB2_36(s); break;
    case 74: BP_U0T[s]=(uint8_t)w4_UPD0_18(s); BP_U1T[s]=(uint8_t)w4_UPD1_18(s); BP_PT[s]=(uint16_t)w2_PROB2_37(s); break;
    case 75: BP_U0T[s]=(uint8_t)w4_UPD0_18(s); BP_U1T[s]=(uint8_t)w4_UPD1_18(s); BP_PT[s]=(uint16_t)w2_PROB2_37(s); break;
    case 76: BP_U0T[s]=(uint8_t)w4_UPD0_19(s); BP_U1T[s]=(uint8_t)w4_UPD1_19(s); BP_PT[s]=(uint16_t)w2_PROB2_38(s); break;
    case 77: BP_U0T[s]=(uint8_t)w4_UPD0_19(s); BP_U1T[s]=(uint8_t)w4_UPD1_19(s); BP_PT[s]=(uint16_t)w2_PROB2_38(s); break;
    case 78: BP_U0T[s]=(uint8_t)w4_UPD0_19(s); BP_U1T[s]=(uint8_t)w4_UPD1_19(s); BP_PT[s]=(uint16_t)w2_PROB2_39(s); break;
    case 79: BP_U0T[s]=(uint8_t)w4_UPD0_19(s); BP_U1T[s]=(uint8_t)w4_UPD1_19(s); BP_PT[s]=(uint16_t)w2_PROB2_39(s); break;
    case 80: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_20(s); BP_PT[s]=(uint16_t)w2_PROB2_40(s); break;
    case 81: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_20(s); BP_PT[s]=(uint16_t)w2_PROB2_40(s); break;
    case 82: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_20(s); BP_PT[s]=(uint16_t)w2_PROB2_41(s); break;
    case 83: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_20(s); BP_PT[s]=(uint16_t)w2_PROB2_41(s); break;
    case 84: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_21(s); BP_PT[s]=(uint16_t)w2_PROB2_42(s); break;
    case 85: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_21(s); BP_PT[s]=(uint16_t)w2_PROB2_42(s); break;
    case 86: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_21(s); BP_PT[s]=(uint16_t)w2_PROB2_43(s); break;
    case 87: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_21(s); BP_PT[s]=(uint16_t)w2_PROB2_43(s); break;
    case 88: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_22(s); BP_PT[s]=(uint16_t)w2_PROB2_44(s); break;
    case 89: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_22(s); BP_PT[s]=(uint16_t)w2_PROB2_44(s); break;
    case 90: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_22(s); BP_PT[s]=(uint16_t)w2_PROB2_45(s); break;
    case 91: BP_U0T[s]=(uint8_t)w16_UPD0_5(s); BP_U1T[s]=(uint8_t)w4_UPD1_22(s); BP_PT[s]=(uint16_t)w2_PROB2_45(s); break;
    case 92: BP_U0T[s]=(uint8_t)w4_UPD0_23(s); BP_U1T[s]=(uint8_t)w4_UPD1_23(s); BP_PT[s]=(uint16_t)w2_PROB2_46(s); break;
    case 93: BP_U0T[s]=(uint8_t)w4_UPD0_23(s); BP_U1T[s]=(uint8_t)w4_UPD1_23(s); BP_PT[s]=(uint16_t)w2_PROB2_46(s); break;
    case 94: BP_U0T[s]=(uint8_t)w4_UPD0_23(s); BP_U1T[s]=(uint8_t)w4_UPD1_23(s); BP_PT[s]=(uint16_t)w2_PROB2_47(s); break;
    case 95: BP_U0T[s]=(uint8_t)w4_UPD0_23(s); BP_U1T[s]=(uint8_t)w4_UPD1_23(s); BP_PT[s]=(uint16_t)w2_PROB2_47(s); break;
    case 96: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_24(s); BP_PT[s]=(uint16_t)w2_PROB2_48(s); break;
    case 97: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_24(s); BP_PT[s]=(uint16_t)w2_PROB2_48(s); break;
    case 98: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_24(s); BP_PT[s]=(uint16_t)w2_PROB2_49(s); break;
    case 99: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_24(s); BP_PT[s]=(uint16_t)w2_PROB2_49(s); break;
    case 100: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_25(s); BP_PT[s]=(uint16_t)w2_PROB2_50(s); break;
    case 101: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_25(s); BP_PT[s]=(uint16_t)w2_PROB2_50(s); break;
    case 102: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_25(s); BP_PT[s]=(uint16_t)w2_PROB2_51(s); break;
    case 103: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_25(s); BP_PT[s]=(uint16_t)w2_PROB2_51(s); break;
    case 104: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_26(s); BP_PT[s]=(uint16_t)w2_PROB2_52(s); break;
    case 105: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_26(s); BP_PT[s]=(uint16_t)w2_PROB2_52(s); break;
    case 106: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_26(s); BP_PT[s]=(uint16_t)w2_PROB2_53(s); break;
    case 107: BP_U0T[s]=(uint8_t)w16_UPD0_6(s); BP_U1T[s]=(uint8_t)w4_UPD1_26(s); BP_PT[s]=(uint16_t)w2_PROB2_53(s); break;
    case 108: BP_U0T[s]=(uint8_t)w4_UPD0_27(s); BP_U1T[s]=(uint8_t)w4_UPD1_27(s); BP_PT[s]=(uint16_t)w4_PROB_27(s); break;
    case 109: BP_U0T[s]=(uint8_t)w4_UPD0_27(s); BP_U1T[s]=(uint8_t)w4_UPD1_27(s); BP_PT[s]=(uint16_t)w4_PROB_27(s); break;
    case 110: BP_U0T[s]=(uint8_t)w4_UPD0_27(s); BP_U1T[s]=(uint8_t)w4_UPD1_27(s); BP_PT[s]=(uint16_t)w4_PROB_27(s); break;
    case 111: BP_U0T[s]=(uint8_t)w4_UPD0_27(s); BP_U1T[s]=(uint8_t)w4_UPD1_27(s); BP_PT[s]=(uint16_t)w4_PROB_27(s); break;
    case 112: BP_U0T[s]=(uint8_t)w4_UPD0_28(s); BP_U1T[s]=(uint8_t)w4_UPD1_28(s); BP_PT[s]=(uint16_t)w2_PROB2_56(s); break;
    case 113: BP_U0T[s]=(uint8_t)w4_UPD0_28(s); BP_U1T[s]=(uint8_t)w4_UPD1_28(s); BP_PT[s]=(uint16_t)w2_PROB2_56(s); break;
    case 114: BP_U0T[s]=(uint8_t)w4_UPD0_28(s); BP_U1T[s]=(uint8_t)w4_UPD1_28(s); BP_PT[s]=(uint16_t)w2_PROB2_57(s); break;
    case 115: BP_U0T[s]=(uint8_t)w4_UPD0_28(s); BP_U1T[s]=(uint8_t)w4_UPD1_28(s); BP_PT[s]=(uint16_t)w2_PROB2_57(s); break;
    case 116: BP_U0T[s]=(uint8_t)w4_UPD0_29(s); BP_U1T[s]=(uint8_t)w4_UPD1_29(s); BP_PT[s]=(uint16_t)w2_PROB2_58(s); break;
    case 117: BP_U0T[s]=(uint8_t)w4_UPD0_29(s); BP_U1T[s]=(uint8_t)w4_UPD1_29(s); BP_PT[s]=(uint16_t)w2_PROB2_58(s); break;
    case 118: BP_U0T[s]=(uint8_t)w4_UPD0_29(s); BP_U1T[s]=(uint8_t)w4_UPD1_29(s); BP_PT[s]=(uint16_t)w2_PROB2_59(s); break;
    case 119: BP_U0T[s]=(uint8_t)w4_UPD0_29(s); BP_U1T[s]=(uint8_t)w4_UPD1_29(s); BP_PT[s]=(uint16_t)w2_PROB2_59(s); break;
    case 120: BP_U0T[s]=(uint8_t)w4_UPD0_30(s); BP_U1T[s]=(uint8_t)w4_UPD1_30(s); BP_PT[s]=(uint16_t)w2_PROB2_60(s); break;
    case 121: BP_U0T[s]=(uint8_t)w4_UPD0_30(s); BP_U1T[s]=(uint8_t)w4_UPD1_30(s); BP_PT[s]=(uint16_t)w2_PROB2_60(s); break;
    case 122: BP_U0T[s]=(uint8_t)w4_UPD0_30(s); BP_U1T[s]=(uint8_t)w4_UPD1_30(s); BP_PT[s]=(uint16_t)w2_PROB2_61(s); break;
    case 123: BP_U0T[s]=(uint8_t)w4_UPD0_30(s); BP_U1T[s]=(uint8_t)w4_UPD1_30(s); BP_PT[s]=(uint16_t)w2_PROB2_61(s); break;
    case 124: BP_U0T[s]=(uint8_t)w4_UPD0_31(s); BP_U1T[s]=(uint8_t)w4_UPD1_31(s); BP_PT[s]=(uint16_t)w2_PROB2_62(s); break;
    case 125: BP_U0T[s]=(uint8_t)w4_UPD0_31(s); BP_U1T[s]=(uint8_t)w4_UPD1_31(s); BP_PT[s]=(uint16_t)w2_PROB2_62(s); break;
    case 126: BP_U0T[s]=(uint8_t)w4_UPD0_31(s); BP_U1T[s]=(uint8_t)w4_UPD1_31(s); BP_PT[s]=(uint16_t)w2_PROB2_63(s); break;
    case 127: BP_U0T[s]=(uint8_t)w4_UPD0_31(s); BP_U1T[s]=(uint8_t)w4_UPD1_31(s); BP_PT[s]=(uint16_t)w2_PROB2_63(s); break;
    case 128: BP_U0T[s]=(uint8_t)w4_UPD0_32(s); BP_U1T[s]=(uint8_t)w4_UPD1_32(s); BP_PT[s]=(uint16_t)w2_PROB2_64(s); break;
    case 129: BP_U0T[s]=(uint8_t)w4_UPD0_32(s); BP_U1T[s]=(uint8_t)w4_UPD1_32(s); BP_PT[s]=(uint16_t)w2_PROB2_64(s); break;
    case 130: BP_U0T[s]=(uint8_t)w4_UPD0_32(s); BP_U1T[s]=(uint8_t)w4_UPD1_32(s); BP_PT[s]=(uint16_t)w2_PROB2_65(s); break;
    case 131: BP_U0T[s]=(uint8_t)w4_UPD0_32(s); BP_U1T[s]=(uint8_t)w4_UPD1_32(s); BP_PT[s]=(uint16_t)w2_PROB2_65(s); break;
    case 132: BP_U0T[s]=(uint8_t)w4_UPD0_33(s); BP_U1T[s]=(uint8_t)w4_UPD1_33(s); BP_PT[s]=(uint16_t)w2_PROB2_66(s); break;
    case 133: BP_U0T[s]=(uint8_t)w4_UPD0_33(s); BP_U1T[s]=(uint8_t)w4_UPD1_33(s); BP_PT[s]=(uint16_t)w2_PROB2_66(s); break;
    case 134: BP_U0T[s]=(uint8_t)w4_UPD0_33(s); BP_U1T[s]=(uint8_t)w4_UPD1_33(s); BP_PT[s]=(uint16_t)w2_PROB2_67(s); break;
    case 135: BP_U0T[s]=(uint8_t)w4_UPD0_33(s); BP_U1T[s]=(uint8_t)w4_UPD1_33(s); BP_PT[s]=(uint16_t)w2_PROB2_67(s); break;
    case 136: BP_U0T[s]=(uint8_t)w4_UPD0_34(s); BP_U1T[s]=(uint8_t)w4_UPD1_34(s); BP_PT[s]=(uint16_t)w2_PROB2_68(s); break;
    case 137: BP_U0T[s]=(uint8_t)w4_UPD0_34(s); BP_U1T[s]=(uint8_t)w4_UPD1_34(s); BP_PT[s]=(uint16_t)w2_PROB2_68(s); break;
    case 138: BP_U0T[s]=(uint8_t)w4_UPD0_34(s); BP_U1T[s]=(uint8_t)w4_UPD1_34(s); BP_PT[s]=(uint16_t)w2_PROB2_69(s); break;
    case 139: BP_U0T[s]=(uint8_t)w4_UPD0_34(s); BP_U1T[s]=(uint8_t)w4_UPD1_34(s); BP_PT[s]=(uint16_t)w2_PROB2_69(s); break;
    case 140: BP_U0T[s]=(uint8_t)w4_UPD0_35(s); BP_U1T[s]=(uint8_t)w4_UPD1_35(s); BP_PT[s]=(uint16_t)w4_PROB_35(s); break;
    case 141: BP_U0T[s]=(uint8_t)w4_UPD0_35(s); BP_U1T[s]=(uint8_t)w4_UPD1_35(s); BP_PT[s]=(uint16_t)w4_PROB_35(s); break;
    case 142: BP_U0T[s]=(uint8_t)w4_UPD0_35(s); BP_U1T[s]=(uint8_t)w4_UPD1_35(s); BP_PT[s]=(uint16_t)w4_PROB_35(s); break;
    case 143: BP_U0T[s]=(uint8_t)w4_UPD0_35(s); BP_U1T[s]=(uint8_t)w4_UPD1_35(s); BP_PT[s]=(uint16_t)w4_PROB_35(s); break;
    case 144: BP_U0T[s]=(uint8_t)w4_UPD0_36(s); BP_U1T[s]=(uint8_t)w4_UPD1_36(s); BP_PT[s]=(uint16_t)w2_PROB2_72(s); break;
    case 145: BP_U0T[s]=(uint8_t)w4_UPD0_36(s); BP_U1T[s]=(uint8_t)w4_UPD1_36(s); BP_PT[s]=(uint16_t)w2_PROB2_72(s); break;
    case 146: BP_U0T[s]=(uint8_t)w4_UPD0_36(s); BP_U1T[s]=(uint8_t)w4_UPD1_36(s); BP_PT[s]=(uint16_t)w2_PROB2_73(s); break;
    case 147: BP_U0T[s]=(uint8_t)w4_UPD0_36(s); BP_U1T[s]=(uint8_t)w4_UPD1_36(s); BP_PT[s]=(uint16_t)w2_PROB2_73(s); break;
    case 148: BP_U0T[s]=(uint8_t)w4_UPD0_37(s); BP_U1T[s]=(uint8_t)w4_UPD1_37(s); BP_PT[s]=(uint16_t)w2_PROB2_74(s); break;
    case 149: BP_U0T[s]=(uint8_t)w4_UPD0_37(s); BP_U1T[s]=(uint8_t)w4_UPD1_37(s); BP_PT[s]=(uint16_t)w2_PROB2_74(s); break;
    case 150: BP_U0T[s]=(uint8_t)w4_UPD0_37(s); BP_U1T[s]=(uint8_t)w4_UPD1_37(s); BP_PT[s]=(uint16_t)w2_PROB2_75(s); break;
    case 151: BP_U0T[s]=(uint8_t)w4_UPD0_37(s); BP_U1T[s]=(uint8_t)w4_UPD1_37(s); BP_PT[s]=(uint16_t)w2_PROB2_75(s); break;
    case 152: BP_U0T[s]=(uint8_t)w4_UPD0_38(s); BP_U1T[s]=(uint8_t)w4_UPD1_38(s); BP_PT[s]=(uint16_t)w2_PROB2_76(s); break;
    case 153: BP_U0T[s]=(uint8_t)w4_UPD0_38(s); BP_U1T[s]=(uint8_t)w4_UPD1_38(s); BP_PT[s]=(uint16_t)w2_PROB2_76(s); break;
    case 154: BP_U0T[s]=(uint8_t)w4_UPD0_38(s); BP_U1T[s]=(uint8_t)w4_UPD1_38(s); BP_PT[s]=(uint16_t)w2_PROB2_77(s); break;
    case 155: BP_U0T[s]=(uint8_t)w4_UPD0_38(s); BP_U1T[s]=(uint8_t)w4_UPD1_38(s); BP_PT[s]=(uint16_t)w2_PROB2_77(s); break;
    case 156: BP_U0T[s]=(uint8_t)w4_UPD0_39(s); BP_U1T[s]=(uint8_t)w4_UPD1_39(s); BP_PT[s]=(uint16_t)w2_PROB2_78(s); break;
    case 157: BP_U0T[s]=(uint8_t)w4_UPD0_39(s); BP_U1T[s]=(uint8_t)w4_UPD1_39(s); BP_PT[s]=(uint16_t)w2_PROB2_78(s); break;
    case 158: BP_U0T[s]=(uint8_t)w4_UPD0_39(s); BP_U1T[s]=(uint8_t)w4_UPD1_39(s); BP_PT[s]=(uint16_t)w2_PROB2_79(s); break;
    case 159: BP_U0T[s]=(uint8_t)w4_UPD0_39(s); BP_U1T[s]=(uint8_t)w4_UPD1_39(s); BP_PT[s]=(uint16_t)w2_PROB2_79(s); break;
    case 160: BP_U0T[s]=(uint8_t)w4_UPD0_40(s); BP_U1T[s]=(uint8_t)w4_UPD1_40(s); BP_PT[s]=(uint16_t)w2_PROB2_80(s); break;
    case 161: BP_U0T[s]=(uint8_t)w4_UPD0_40(s); BP_U1T[s]=(uint8_t)w4_UPD1_40(s); BP_PT[s]=(uint16_t)w2_PROB2_80(s); break;
    case 162: BP_U0T[s]=(uint8_t)w4_UPD0_40(s); BP_U1T[s]=(uint8_t)w4_UPD1_40(s); BP_PT[s]=(uint16_t)w2_PROB2_81(s); break;
    case 163: BP_U0T[s]=(uint8_t)w4_UPD0_40(s); BP_U1T[s]=(uint8_t)w4_UPD1_40(s); BP_PT[s]=(uint16_t)w2_PROB2_81(s); break;
    case 164: BP_U0T[s]=(uint8_t)w4_UPD0_41(s); BP_U1T[s]=(uint8_t)w4_UPD1_41(s); BP_PT[s]=(uint16_t)w2_PROB2_82(s); break;
    case 165: BP_U0T[s]=(uint8_t)w4_UPD0_41(s); BP_U1T[s]=(uint8_t)w4_UPD1_41(s); BP_PT[s]=(uint16_t)w2_PROB2_82(s); break;
    case 166: BP_U0T[s]=(uint8_t)w4_UPD0_41(s); BP_U1T[s]=(uint8_t)w4_UPD1_41(s); BP_PT[s]=(uint16_t)w2_PROB2_83(s); break;
    case 167: BP_U0T[s]=(uint8_t)w4_UPD0_41(s); BP_U1T[s]=(uint8_t)w4_UPD1_41(s); BP_PT[s]=(uint16_t)w2_PROB2_83(s); break;
    case 168: BP_U0T[s]=(uint8_t)w4_UPD0_42(s); BP_U1T[s]=(uint8_t)w4_UPD1_42(s); BP_PT[s]=(uint16_t)w2_PROB2_84(s); break;
    case 169: BP_U0T[s]=(uint8_t)w4_UPD0_42(s); BP_U1T[s]=(uint8_t)w4_UPD1_42(s); BP_PT[s]=(uint16_t)w2_PROB2_84(s); break;
    case 170: BP_U0T[s]=(uint8_t)w4_UPD0_42(s); BP_U1T[s]=(uint8_t)w4_UPD1_42(s); BP_PT[s]=(uint16_t)w2_PROB2_85(s); break;
    case 171: BP_U0T[s]=(uint8_t)w4_UPD0_42(s); BP_U1T[s]=(uint8_t)w4_UPD1_42(s); BP_PT[s]=(uint16_t)w2_PROB2_85(s); break;
    case 172: BP_U0T[s]=(uint8_t)w4_UPD0_43(s); BP_U1T[s]=(uint8_t)w4_UPD1_43(s); BP_PT[s]=(uint16_t)w2_PROB2_86(s); break;
    case 173: BP_U0T[s]=(uint8_t)w4_UPD0_43(s); BP_U1T[s]=(uint8_t)w4_UPD1_43(s); BP_PT[s]=(uint16_t)w2_PROB2_86(s); break;
    case 174: BP_U0T[s]=(uint8_t)w4_UPD0_43(s); BP_U1T[s]=(uint8_t)w4_UPD1_43(s); BP_PT[s]=(uint16_t)w2_PROB2_87(s); break;
    case 175: BP_U0T[s]=(uint8_t)w4_UPD0_43(s); BP_U1T[s]=(uint8_t)w4_UPD1_43(s); BP_PT[s]=(uint16_t)w2_PROB2_87(s); break;
    case 176: BP_U0T[s]=(uint8_t)w4_UPD0_44(s); BP_U1T[s]=(uint8_t)w4_UPD1_44(s); BP_PT[s]=(uint16_t)w2_PROB2_88(s); break;
    case 177: BP_U0T[s]=(uint8_t)w4_UPD0_44(s); BP_U1T[s]=(uint8_t)w4_UPD1_44(s); BP_PT[s]=(uint16_t)w2_PROB2_88(s); break;
    case 178: BP_U0T[s]=(uint8_t)w4_UPD0_44(s); BP_U1T[s]=(uint8_t)w4_UPD1_44(s); BP_PT[s]=(uint16_t)w2_PROB2_89(s); break;
    case 179: BP_U0T[s]=(uint8_t)w4_UPD0_44(s); BP_U1T[s]=(uint8_t)w4_UPD1_44(s); BP_PT[s]=(uint16_t)w2_PROB2_89(s); break;
    case 180: BP_U0T[s]=(uint8_t)w4_UPD0_45(s); BP_U1T[s]=(uint8_t)w4_UPD1_45(s); BP_PT[s]=(uint16_t)w2_PROB2_90(s); break;
    case 181: BP_U0T[s]=(uint8_t)w4_UPD0_45(s); BP_U1T[s]=(uint8_t)w4_UPD1_45(s); BP_PT[s]=(uint16_t)w2_PROB2_90(s); break;
    case 182: BP_U0T[s]=(uint8_t)w4_UPD0_45(s); BP_U1T[s]=(uint8_t)w4_UPD1_45(s); BP_PT[s]=(uint16_t)w2_PROB2_91(s); break;
    case 183: BP_U0T[s]=(uint8_t)w4_UPD0_45(s); BP_U1T[s]=(uint8_t)w4_UPD1_45(s); BP_PT[s]=(uint16_t)w2_PROB2_91(s); break;
    case 184: BP_U0T[s]=(uint8_t)w4_UPD0_46(s); BP_U1T[s]=(uint8_t)w4_UPD1_46(s); BP_PT[s]=(uint16_t)w2_PROB2_92(s); break;
    case 185: BP_U0T[s]=(uint8_t)w4_UPD0_46(s); BP_U1T[s]=(uint8_t)w4_UPD1_46(s); BP_PT[s]=(uint16_t)w2_PROB2_92(s); break;
    case 186: BP_U0T[s]=(uint8_t)w4_UPD0_46(s); BP_U1T[s]=(uint8_t)w4_UPD1_46(s); BP_PT[s]=(uint16_t)w2_PROB2_93(s); break;
    case 187: BP_U0T[s]=(uint8_t)w4_UPD0_46(s); BP_U1T[s]=(uint8_t)w4_UPD1_46(s); BP_PT[s]=(uint16_t)w2_PROB2_93(s); break;
    case 188: BP_U0T[s]=(uint8_t)w4_UPD0_47(s); BP_U1T[s]=(uint8_t)w4_UPD1_47(s); BP_PT[s]=(uint16_t)w2_PROB2_94(s); break;
    case 189: BP_U0T[s]=(uint8_t)w4_UPD0_47(s); BP_U1T[s]=(uint8_t)w4_UPD1_47(s); BP_PT[s]=(uint16_t)w2_PROB2_94(s); break;
    case 190: BP_U0T[s]=(uint8_t)w4_UPD0_47(s); BP_U1T[s]=(uint8_t)w4_UPD1_47(s); BP_PT[s]=(uint16_t)w2_PROB2_95(s); break;
    case 191: BP_U0T[s]=(uint8_t)w4_UPD0_47(s); BP_U1T[s]=(uint8_t)w4_UPD1_47(s); BP_PT[s]=(uint16_t)w2_PROB2_95(s); break;
    case 192: BP_U0T[s]=(uint8_t)w4_UPD0_48(s); BP_U1T[s]=(uint8_t)w4_UPD1_48(s); BP_PT[s]=(uint16_t)w2_PROB2_96(s); break;
    case 193: BP_U0T[s]=(uint8_t)w4_UPD0_48(s); BP_U1T[s]=(uint8_t)w4_UPD1_48(s); BP_PT[s]=(uint16_t)w2_PROB2_96(s); break;
    case 194: BP_U0T[s]=(uint8_t)w4_UPD0_48(s); BP_U1T[s]=(uint8_t)w4_UPD1_48(s); BP_PT[s]=(uint16_t)w2_PROB2_97(s); break;
    case 195: BP_U0T[s]=(uint8_t)w4_UPD0_48(s); BP_U1T[s]=(uint8_t)w4_UPD1_48(s); BP_PT[s]=(uint16_t)w2_PROB2_97(s); break;
    case 196: BP_U0T[s]=(uint8_t)w4_UPD0_49(s); BP_U1T[s]=(uint8_t)w4_UPD1_49(s); BP_PT[s]=(uint16_t)w2_PROB2_98(s); break;
    case 197: BP_U0T[s]=(uint8_t)w4_UPD0_49(s); BP_U1T[s]=(uint8_t)w4_UPD1_49(s); BP_PT[s]=(uint16_t)w2_PROB2_98(s); break;
    case 198: BP_U0T[s]=(uint8_t)w4_UPD0_49(s); BP_U1T[s]=(uint8_t)w4_UPD1_49(s); BP_PT[s]=(uint16_t)w2_PROB2_99(s); break;
    case 199: BP_U0T[s]=(uint8_t)w4_UPD0_49(s); BP_U1T[s]=(uint8_t)w4_UPD1_49(s); BP_PT[s]=(uint16_t)w2_PROB2_99(s); break;
    case 200: BP_U0T[s]=(uint8_t)w4_UPD0_50(s); BP_U1T[s]=(uint8_t)w4_UPD1_50(s); BP_PT[s]=(uint16_t)w4_PROB_50(s); break;
    case 201: BP_U0T[s]=(uint8_t)w4_UPD0_50(s); BP_U1T[s]=(uint8_t)w4_UPD1_50(s); BP_PT[s]=(uint16_t)w4_PROB_50(s); break;
    case 202: BP_U0T[s]=(uint8_t)w4_UPD0_50(s); BP_U1T[s]=(uint8_t)w4_UPD1_50(s); BP_PT[s]=(uint16_t)w4_PROB_50(s); break;
    case 203: BP_U0T[s]=(uint8_t)w4_UPD0_50(s); BP_U1T[s]=(uint8_t)w4_UPD1_50(s); BP_PT[s]=(uint16_t)w4_PROB_50(s); break;
    case 204: BP_U0T[s]=(uint8_t)w4_UPD0_51(s); BP_U1T[s]=(uint8_t)w4_UPD1_51(s); BP_PT[s]=(uint16_t)w2_PROB2_102(s); break;
    case 205: BP_U0T[s]=(uint8_t)w4_UPD0_51(s); BP_U1T[s]=(uint8_t)w4_UPD1_51(s); BP_PT[s]=(uint16_t)w2_PROB2_102(s); break;
    case 206: BP_U0T[s]=(uint8_t)w4_UPD0_51(s); BP_U1T[s]=(uint8_t)w4_UPD1_51(s); BP_PT[s]=(uint16_t)w2_PROB2_103(s); break;
    case 207: BP_U0T[s]=(uint8_t)w4_UPD0_51(s); BP_U1T[s]=(uint8_t)w4_UPD1_51(s); BP_PT[s]=(uint16_t)w2_PROB2_103(s); break;
    case 208: BP_U0T[s]=(uint8_t)w4_UPD0_52(s); BP_U1T[s]=(uint8_t)w4_UPD1_52(s); BP_PT[s]=(uint16_t)w2_PROB2_104(s); break;
    case 209: BP_U0T[s]=(uint8_t)w4_UPD0_52(s); BP_U1T[s]=(uint8_t)w4_UPD1_52(s); BP_PT[s]=(uint16_t)w2_PROB2_104(s); break;
    case 210: BP_U0T[s]=(uint8_t)w4_UPD0_52(s); BP_U1T[s]=(uint8_t)w4_UPD1_52(s); BP_PT[s]=(uint16_t)w2_PROB2_105(s); break;
    case 211: BP_U0T[s]=(uint8_t)w4_UPD0_52(s); BP_U1T[s]=(uint8_t)w4_UPD1_52(s); BP_PT[s]=(uint16_t)w2_PROB2_105(s); break;
    case 212: BP_U0T[s]=(uint8_t)w4_UPD0_53(s); BP_U1T[s]=(uint8_t)w4_UPD1_53(s); BP_PT[s]=(uint16_t)w2_PROB2_106(s); break;
    case 213: BP_U0T[s]=(uint8_t)w4_UPD0_53(s); BP_U1T[s]=(uint8_t)w4_UPD1_53(s); BP_PT[s]=(uint16_t)w2_PROB2_106(s); break;
    case 214: BP_U0T[s]=(uint8_t)w4_UPD0_53(s); BP_U1T[s]=(uint8_t)w4_UPD1_53(s); BP_PT[s]=(uint16_t)w2_PROB2_107(s); break;
    case 215: BP_U0T[s]=(uint8_t)w4_UPD0_53(s); BP_U1T[s]=(uint8_t)w4_UPD1_53(s); BP_PT[s]=(uint16_t)w2_PROB2_107(s); break;
    case 216: BP_U0T[s]=(uint8_t)w4_UPD0_54(s); BP_U1T[s]=(uint8_t)w4_UPD1_54(s); BP_PT[s]=(uint16_t)w2_PROB2_108(s); break;
    case 217: BP_U0T[s]=(uint8_t)w4_UPD0_54(s); BP_U1T[s]=(uint8_t)w4_UPD1_54(s); BP_PT[s]=(uint16_t)w2_PROB2_108(s); break;
    case 218: BP_U0T[s]=(uint8_t)w4_UPD0_54(s); BP_U1T[s]=(uint8_t)w4_UPD1_54(s); BP_PT[s]=(uint16_t)w2_PROB2_109(s); break;
    case 219: BP_U0T[s]=(uint8_t)w4_UPD0_54(s); BP_U1T[s]=(uint8_t)w4_UPD1_54(s); BP_PT[s]=(uint16_t)w2_PROB2_109(s); break;
    case 220: BP_U0T[s]=(uint8_t)w4_UPD0_55(s); BP_U1T[s]=(uint8_t)w4_UPD1_55(s); BP_PT[s]=(uint16_t)w2_PROB2_110(s); break;
    case 221: BP_U0T[s]=(uint8_t)w4_UPD0_55(s); BP_U1T[s]=(uint8_t)w4_UPD1_55(s); BP_PT[s]=(uint16_t)w2_PROB2_110(s); break;
    case 222: BP_U0T[s]=(uint8_t)w4_UPD0_55(s); BP_U1T[s]=(uint8_t)w4_UPD1_55(s); BP_PT[s]=(uint16_t)w2_PROB2_111(s); break;
    case 223: BP_U0T[s]=(uint8_t)w4_UPD0_55(s); BP_U1T[s]=(uint8_t)w4_UPD1_55(s); BP_PT[s]=(uint16_t)w2_PROB2_111(s); break;
    case 224: BP_U0T[s]=(uint8_t)w4_UPD0_56(s); BP_U1T[s]=(uint8_t)w4_UPD1_56(s); BP_PT[s]=(uint16_t)w2_PROB2_112(s); break;
    case 225: BP_U0T[s]=(uint8_t)w4_UPD0_56(s); BP_U1T[s]=(uint8_t)w4_UPD1_56(s); BP_PT[s]=(uint16_t)w2_PROB2_112(s); break;
    case 226: BP_U0T[s]=(uint8_t)w4_UPD0_56(s); BP_U1T[s]=(uint8_t)w4_UPD1_56(s); BP_PT[s]=(uint16_t)w2_PROB2_113(s); break;
    case 227: BP_U0T[s]=(uint8_t)w4_UPD0_56(s); BP_U1T[s]=(uint8_t)w4_UPD1_56(s); BP_PT[s]=(uint16_t)w2_PROB2_113(s); break;
    case 228: BP_U0T[s]=(uint8_t)w4_UPD0_57(s); BP_U1T[s]=(uint8_t)w4_UPD1_57(s); BP_PT[s]=(uint16_t)w2_PROB2_114(s); break;
    case 229: BP_U0T[s]=(uint8_t)w4_UPD0_57(s); BP_U1T[s]=(uint8_t)w4_UPD1_57(s); BP_PT[s]=(uint16_t)w2_PROB2_114(s); break;
    case 230: BP_U0T[s]=(uint8_t)w4_UPD0_57(s); BP_U1T[s]=(uint8_t)w4_UPD1_57(s); BP_PT[s]=(uint16_t)w2_PROB2_115(s); break;
    case 231: BP_U0T[s]=(uint8_t)w4_UPD0_57(s); BP_U1T[s]=(uint8_t)w4_UPD1_57(s); BP_PT[s]=(uint16_t)w2_PROB2_115(s); break;
    case 232: BP_U0T[s]=(uint8_t)w4_UPD0_58(s); BP_U1T[s]=(uint8_t)w4_UPD1_58(s); BP_PT[s]=(uint16_t)w2_PROB2_116(s); break;
    case 233: BP_U0T[s]=(uint8_t)w4_UPD0_58(s); BP_U1T[s]=(uint8_t)w4_UPD1_58(s); BP_PT[s]=(uint16_t)w2_PROB2_116(s); break;
    case 234: BP_U0T[s]=(uint8_t)w4_UPD0_58(s); BP_U1T[s]=(uint8_t)w4_UPD1_58(s); BP_PT[s]=(uint16_t)w2_PROB2_117(s); break;
    case 235: BP_U0T[s]=(uint8_t)w4_UPD0_58(s); BP_U1T[s]=(uint8_t)w4_UPD1_58(s); BP_PT[s]=(uint16_t)w2_PROB2_117(s); break;
    case 236: BP_U0T[s]=(uint8_t)w4_UPD0_59(s); BP_U1T[s]=(uint8_t)w4_UPD1_59(s); BP_PT[s]=(uint16_t)w2_PROB2_118(s); break;
    case 237: BP_U0T[s]=(uint8_t)w4_UPD0_59(s); BP_U1T[s]=(uint8_t)w4_UPD1_59(s); BP_PT[s]=(uint16_t)w2_PROB2_118(s); break;
    case 238: BP_U0T[s]=(uint8_t)w4_UPD0_59(s); BP_U1T[s]=(uint8_t)w4_UPD1_59(s); BP_PT[s]=(uint16_t)w2_PROB2_119(s); break;
    case 239: BP_U0T[s]=(uint8_t)w4_UPD0_59(s); BP_U1T[s]=(uint8_t)w4_UPD1_59(s); BP_PT[s]=(uint16_t)w2_PROB2_119(s); break;
    case 240: BP_U0T[s]=(uint8_t)w4_UPD0_60(s); BP_U1T[s]=(uint8_t)w4_UPD1_60(s); BP_PT[s]=(uint16_t)w2_PROB2_120(s); break;
    case 241: BP_U0T[s]=(uint8_t)w4_UPD0_60(s); BP_U1T[s]=(uint8_t)w4_UPD1_60(s); BP_PT[s]=(uint16_t)w2_PROB2_120(s); break;
    case 242: BP_U0T[s]=(uint8_t)w4_UPD0_60(s); BP_U1T[s]=(uint8_t)w4_UPD1_60(s); BP_PT[s]=(uint16_t)w2_PROB2_121(s); break;
    case 243: BP_U0T[s]=(uint8_t)w4_UPD0_60(s); BP_U1T[s]=(uint8_t)w4_UPD1_60(s); BP_PT[s]=(uint16_t)w2_PROB2_121(s); break;
    case 244: BP_U0T[s]=(uint8_t)w4_UPD0_61(s); BP_U1T[s]=(uint8_t)w4_UPD1_61(s); BP_PT[s]=(uint16_t)w2_PROB2_122(s); break;
    case 245: BP_U0T[s]=(uint8_t)w4_UPD0_61(s); BP_U1T[s]=(uint8_t)w4_UPD1_61(s); BP_PT[s]=(uint16_t)w2_PROB2_122(s); break;
    case 246: BP_U0T[s]=(uint8_t)w4_UPD0_61(s); BP_U1T[s]=(uint8_t)w4_UPD1_61(s); BP_PT[s]=(uint16_t)w2_PROB2_123(s); break;
    case 247: BP_U0T[s]=(uint8_t)w4_UPD0_61(s); BP_U1T[s]=(uint8_t)w4_UPD1_61(s); BP_PT[s]=(uint16_t)w2_PROB2_123(s); break;
    case 248: BP_U0T[s]=(uint8_t)w4_UPD0_62(s); BP_U1T[s]=(uint8_t)w4_UPD1_62(s); BP_PT[s]=(uint16_t)w4_PROB_62(s); break;
    case 249: BP_U0T[s]=(uint8_t)w4_UPD0_62(s); BP_U1T[s]=(uint8_t)w4_UPD1_62(s); BP_PT[s]=(uint16_t)w4_PROB_62(s); break;
    case 250: BP_U0T[s]=(uint8_t)w4_UPD0_62(s); BP_U1T[s]=(uint8_t)w4_UPD1_62(s); BP_PT[s]=(uint16_t)w4_PROB_62(s); break;
    case 251: BP_U0T[s]=(uint8_t)w4_UPD0_62(s); BP_U1T[s]=(uint8_t)w4_UPD1_62(s); BP_PT[s]=(uint16_t)w4_PROB_62(s); break;
    case 252: BP_U0T[s]=(uint8_t)w4_UPD0_63(s); BP_U1T[s]=(uint8_t)w4_UPD1_63(s); BP_PT[s]=(uint16_t)w2_PROB2_126(s); break;
    case 253: BP_U0T[s]=(uint8_t)w4_UPD0_63(s); BP_U1T[s]=(uint8_t)w4_UPD1_63(s); BP_PT[s]=(uint16_t)w2_PROB2_126(s); break;
    case 254: BP_U0T[s]=(uint8_t)w4_UPD0_63(s); BP_U1T[s]=(uint8_t)w4_UPD1_63(s); BP_PT[s]=(uint16_t)w2_PROB2_127(s); break;
    case 255: BP_U0T[s]=(uint8_t)w4_UPD0_63(s); BP_U1T[s]=(uint8_t)w4_UPD1_63(s); BP_PT[s]=(uint16_t)w2_PROB2_127(s); break;
  } } }
