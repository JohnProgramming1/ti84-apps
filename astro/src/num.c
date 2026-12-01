#include "astro.h"

/* Parses  [-]digits[.digits][E[-]digits]  with no trailing junk. */
int num_parse(const char *s, real *out)
{
    real v = 0, scale = 1;
    int neg = 0, digits = 0, ex = 0, eneg = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; digits++; }
    if (*s == '.') {
        s++;
        while (*s >= '0' && *s <= '9') { scale /= 10; v += (*s - '0') * scale; s++; digits++; }
    }
    if (!digits) return 0;
    if (*s == 'E') {
        int ed = 0;
        s++;
        if (*s == '-') { eneg = 1; s++; }
        while (*s >= '0' && *s <= '9') { ex = ex * 10 + (*s - '0'); s++; ed++; if (ex > 300) return 0; }
        if (!ed) return 0;
    }
    if (*s) return 0;
    while (ex-- > 0) { if (eneg) v /= 10; else v *= 10; }
    *out = neg ? -v : v;
    return 1;
}

/* 6 significant digits; plain decimal for 0.001 <= |x| < 1e9, else d.dddddE±n */
void num_format(real x, char *buf)
{
    char d[7];
    int e = 0, i, last;
    int32_t n;
    char *p = buf;

    if (x != x || x > 1e300L || x < -1e300L) { buf[0] = '-'; buf[1] = '-'; buf[2] = '-'; buf[3] = 0; return; }
    if (x == 0) { buf[0] = '0'; buf[1] = 0; return; }
    if (x < 0) { *p++ = '-'; x = -x; }
    while (x >= 10) { x /= 10; e++; }
    while (x < 1) { x *= 10; e--; }
    n = (int32_t)(x * 100000 + 0.5L);
    if (n >= 1000000) { n /= 10; e++; }
    for (i = 5; i >= 0; i--) { d[i] = (char)('0' + n % 10); n /= 10; }
    d[6] = 0;
    last = 5;
    while (last > 0 && d[last] == '0') last--;   /* index of last non-zero digit */

    if (e >= -3 && e < 9) {
        if (e >= 0) {
            for (i = 0; i <= e; i++) *p++ = (i <= 5) ? d[i] : '0';
            if (last > e) {
                *p++ = '.';
                for (i = e + 1; i <= last; i++) *p++ = d[i];
            }
        } else {
            *p++ = '0'; *p++ = '.';
            for (i = -1; i > e; i--) *p++ = '0';
            for (i = 0; i <= last; i++) *p++ = d[i];
        }
    } else {
        *p++ = d[0];
        if (last > 0) {
            *p++ = '.';
            for (i = 1; i <= last; i++) *p++ = d[i];
        }
        *p++ = 'E';
        if (e < 0) { *p++ = '-'; e = -e; }
        if (e >= 100) { *p++ = (char)('0' + e / 100); e %= 100; *p++ = (char)('0' + e / 10); }
        else if (e >= 10) *p++ = (char)('0' + e / 10);
        *p++ = (char)('0' + e % 10);
    }
    *p = 0;
}
