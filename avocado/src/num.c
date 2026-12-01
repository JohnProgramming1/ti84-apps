#include "kit.h"

int is_bad(real x) { return x != x || x > 1e300L || x < -1e300L; }
real clean(real x) { return (x < 1e-12L && x > -1e-12L) ? 0 : x; }

int is_int(real x)
{
    real r;
    if (is_bad(x) || x > 2e9L || x < -2e9L) return 0;
    r = x - (real)(int64_t)(x < 0 ? x - 0.5L : x + 0.5L);
    return r < 1e-9L && r > -1e-9L;
}

char *put_int(char *p, int64_t v)
{
    char t[24];
    int n = 0;
    uint64_t u = (uint64_t)v;
    if (v < 0) { *p++ = '-'; u = 0 - u; }
    do { t[n++] = (char)('0' + (int)(u % 10)); u /= 10; } while (u);
    while (n) *p++ = t[--n];
    *p = 0;
    return p;
}

void num_format(real x, char *buf) { num_fmt(x, 10, buf); }

/* sig significant digits; plain decimal for 1e-4 <= |x| < 1e10, else d.dddE±n */
void num_fmt(real x, int sig, char *buf)
{
    char d[11];
    int e = 0, i, last;
    int64_t n;
    char *p = buf;

    if (is_bad(x)) { buf[0] = 'u'; buf[1] = 'n'; buf[2] = 'd'; buf[3] = 'e'; buf[4] = 'f'; buf[5] = 0; return; }
    if (x == 0) { buf[0] = '0'; buf[1] = 0; return; }
    if (x < 0) { *p++ = '-'; x = -x; }
    while (x >= 10) { x /= 10; e++; }
    while (x < 1) { x *= 10; e--; }
    n = (int64_t)(x * 1e9L + 0.5L);
    if (n >= 10000000000LL) { n /= 10; e++; }
    if (sig < 10) {                      /* round to fewer digits */
        int64_t m = 1;
        for (i = sig; i < 10; i++) m *= 10;
        n = (n + m / 2) / m * m;
        if (n >= 10000000000LL) { n /= 10; e++; }
    }
    for (i = 9; i >= 0; i--) { d[i] = (char)('0' + (int)(n % 10)); n /= 10; }
    last = 9;
    while (last > 0 && d[last] == '0') last--;

    if (e >= -4 && e <= 9) {
        if (e >= 0) {
            for (i = 0; i <= e; i++) *p++ = d[i];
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
        p = put_int(p, e);
    }
    *p = 0;
}

/* continued fractions: x = p/q with q <= maxq, within tol (relative above 1) */
int num_frac2(real x, int32_t maxq, real rtol, int32_t *p, int32_t *q)
{
    int64_t h0 = 0, h1 = 1, k0 = 1, k1 = 0, a, h2, k2;
    real y, ax, tol, diff;
    int neg = x < 0, i;
    if (is_bad(x)) return 0;
    ax = neg ? -x : x;
    if (ax > 1e8L) return 0;
    tol = rtol * (ax > 1 ? ax : 1);
    y = ax;
    for (i = 0; i < 24; i++) {
        a = (int64_t)y;
        h2 = a * h1 + h0; k2 = a * k1 + k0;
        if (k2 > maxq || h2 > 2000000000LL) return 0;
        h0 = h1; h1 = h2; k0 = k1; k1 = k2;
        diff = ax - (real)h1 / (real)k1;
        if (diff < 0) diff = -diff;
        if (diff <= tol) { *p = (int32_t)(neg ? -h1 : h1); *q = (int32_t)k1; return 1; }
        y -= (real)a;
        if (y < 1e-13L) return 0;
        y = 1 / y;
    }
    return 0;
}

/* strict version used for display: a random irrational almost never passes */
int num_frac(real x, int32_t *p, int32_t *q) { return num_frac2(x, 5000, 5e-13L, p, q); }

void num_nice(real x, char *buf)
{
    int32_t p, q;
    x = clean(x);
    if (num_frac(x, &p, &q) && q > 1) {
        buf = put_int(buf, p);
        *buf++ = '/';
        put_int(buf, q);
    } else {
        num_format(x, buf);
    }
}

/* n = out^k * in, pulling every perfect k-th power out of n (n >= 0) */
void simplify_root(int32_t n, int k, int32_t *out, int32_t *in)
{
    int32_t f, o = 1;
    if (n > 1) {
        for (f = 2;; f++) {
            int32_t fk = 1;
            int i, over = 0;
            for (i = 0; i < k; i++) {
                if (fk > n / f) { over = 1; break; }
                fk *= f;
            }
            if (over || fk > n) break;
            while (n % fk == 0) { n /= fk; o *= f; }
        }
    }
    *out = o; *in = n;
}
