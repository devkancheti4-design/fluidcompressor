/* pyrepr.h - Python repr of a finite double, from C's correctly rounded printf (from the shz codec). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* ---- the law's text side: Python's repr of a finite double, built from C's correctly rounded printf ---- */
static int short_repr(double d, char *out) {
    char e[48]; int n;
    /* the shortest round-trip precision: correctly rounded p digits round-trip for every p >= the shortest, never
       below it (a shorter rounding is never closer), so a binary search over p in [1, 17] finds it in 5 tries */
    int lo = 1, hi = 17;
    while (lo < hi) { int mid = (lo + hi) >> 1; snprintf(e, sizeof e, "%.*e", mid - 1, d); if (strtod(e, NULL) == d) hi = mid; else lo = mid + 1; }
    snprintf(e, sizeof e, "%.*e", lo - 1, d);
    if (strtod(e, NULL) != d) return -1;
    char dig[24]; int nd = 0, neg = e[0] == '-', k = neg;
    for (; e[k] && e[k] != 'e'; k++) if (e[k] >= '0' && e[k] <= '9') dig[nd++] = e[k];
    int ex = atoi(e + k + 1), decpt = ex + 1;
    while (nd > 1 && dig[nd - 1] == '0') nd--;
    n = 0; if (neg) out[n++] = '-';
    if (decpt > -4 && decpt <= 16) {
        if (decpt <= 0) { out[n++] = '0'; out[n++] = '.'; for (int z = 0; z < -decpt; z++) out[n++] = '0'; for (int z = 0; z < nd; z++) out[n++] = dig[z]; }
        else if (decpt >= nd) { for (int z = 0; z < nd; z++) out[n++] = dig[z]; for (int z = nd; z < decpt; z++) out[n++] = '0'; out[n++] = '.'; out[n++] = '0'; }
        else { for (int z = 0; z < decpt; z++) out[n++] = dig[z]; out[n++] = '.'; for (int z = decpt; z < nd; z++) out[n++] = dig[z]; }
    } else {
        out[n++] = dig[0]; if (nd > 1) { out[n++] = '.'; for (int z = 1; z < nd; z++) out[n++] = dig[z]; }
        n += snprintf(out + n, 12, "e%c%02d", decpt - 1 < 0 ? '-' : '+', decpt - 1 < 0 ? 1 - decpt : decpt - 1);
    }
    out[n] = 0; return n;
}

/* format d with exactly p significant digits in Python's repr layout; returns the length */
static int fmt_p(double d, int p, char *out) {
    char e[48]; snprintf(e, sizeof e, "%.*e", p - 1, d);
    char dig[24]; int nd = 0, neg = e[0] == '-', k = neg, n = 0;
    for (; e[k] && e[k] != 'e'; k++) if (e[k] >= '0' && e[k] <= '9') dig[nd++] = e[k];
    int decpt = atoi(e + k + 1) + 1;
    while (nd > 1 && dig[nd - 1] == '0') nd--;
    if (neg) out[n++] = '-';
    if (decpt > -4 && decpt <= 16) {
        if (decpt <= 0) { out[n++] = '0'; out[n++] = '.'; for (int z = 0; z < -decpt; z++) out[n++] = '0'; for (int z = 0; z < nd; z++) out[n++] = dig[z]; }
        else if (decpt >= nd) { for (int z = 0; z < nd; z++) out[n++] = dig[z]; for (int z = nd; z < decpt; z++) out[n++] = '0'; out[n++] = '.'; out[n++] = '0'; }
        else { for (int z = 0; z < decpt; z++) out[n++] = dig[z]; out[n++] = '.'; for (int z = decpt; z < nd; z++) out[n++] = dig[z]; }
    } else {
        out[n++] = dig[0]; if (nd > 1) { out[n++] = '.'; for (int z = 1; z < nd; z++) out[n++] = dig[z]; }
        n += snprintf(out + n, 12, "e%c%02d", decpt - 1 < 0 ? '-' : '+', decpt - 1 < 0 ? 1 - decpt : decpt - 1);
    }
    out[n] = 0; return n;
}
/* is tok (len bytes, value d) exactly Python's repr of d?  2 printf calls and 1 strtod */
static int is_repr(const char *tok, int len, double d) {
    int p0 = 0, lead = 1;
    for (int k = 0; k < len && tok[k] != 'e' && tok[k] != 'E'; k++) {
        if (tok[k] >= '1' && tok[k] <= '9') { lead = 0; p0++; } else if (tok[k] == '0' && !lead) p0++;
    }
    if (p0 < 1 || p0 > 17) return 0;
    char rb[48];
    if (fmt_p(d, p0, rb) != len || memcmp(rb, tok, (size_t)len)) return 0;
    if (p0 > 1) { char e[48]; snprintf(e, sizeof e, "%.*e", p0 - 2, d); if (strtod(e, NULL) == d) return 0; }
    return 1;
}

