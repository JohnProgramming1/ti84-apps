/* Small helpers for building result lines. Included by the calculator files. */
#ifndef OUT_H
#define OUT_H
#include "kit.h"
#include <math.h>
#include <string.h>

#define U __attribute__((unused))
#define PI 3.14159265358979323846L

U static void nl(Out *o)
{
    if (o->n < OUTL) o->n++;
    o->pos = 0;
    o->line[o->n - 1][0] = 0;
}
U static void S(Out *o, const char *s)
{
    char *l = o->line[o->n - 1];
    while (*s && o->pos < 42) l[o->pos++] = *s++;
    l[o->pos] = 0;
}
U static void N(Out *o, real x) { char t[24]; num_format(clean(x), t); S(o, t); }
U static void Q(Out *o, real x) { char t[24]; num_nice(x, t); S(o, t); }
/* fraction when rational, otherwise 6 significant digits (for lists of roots) */
U static void Q6(Out *o, real x)
{
    char t[24];
    int32_t p, q;
    x = clean(x);
    if (num_frac(x, &p, &q)) num_nice(x, t); else num_fmt(x, 6, t);
    S(o, t);
}
U static void I(Out *o, int64_t v) { char t[24]; put_int(t, v); S(o, t); }
U static void MSG(Out *o, const char *s) { nl(o); S(o, s); }
U static void LS(Out *o, const char *label, const char *s) { nl(o); S(o, label); S(o, "\t"); S(o, s); }
/* label, decimal value, and "= p/q" when the value is a simple fraction and it fits */
U static void LV(Out *o, const char *label, real x)
{
    int32_t p, q;
    char d[24], f[24];
    int col = (int)strlen(label) + 1;
    if (col < 14) col = 14;
    num_format(clean(x), d);
    nl(o); S(o, label); S(o, "\t"); S(o, d);
    if (num_frac(clean(x), &p, &q) && q > 1) {
        num_nice(x, f);
        if (col + (int)strlen(d) + 3 + (int)strlen(f) <= 39) { S(o, " = "); S(o, f); }
    }
}
/* long text placed right after its label; wraps onto a second line */
U static void LONG(Out *o, const char *label, const char *s)
{
    int room = 38 - (int)strlen(label), n = (int)strlen(s);
    nl(o); S(o, label); S(o, "\v");
    if (n <= room) { S(o, s); return; }
    {
        char t[44];
        int cut = room;
        while (cut > room - 14 && s[cut] != ' ' && s[cut] != '(') cut--;
        if (cut <= room - 14) cut = room;
        memcpy(t, s, (size_t)cut); t[cut] = 0;
        S(o, t);
        nl(o); S(o, " \v"); 
        s += cut + (s[cut] == ' ');
        if ((int)strlen(s) > 36) { memcpy(t, s, 33); t[33] = '.'; t[34] = '.'; t[35] = '.'; t[36] = 0; S(o, t); }
        else S(o, s);
    }
}
/* a*sqrt(b) with a >= 0 */
U static void RAD(Out *o, int32_t a, int32_t b)
{
    if (b == 1 || a == 0) { I(o, a); return; }
    if (a != 1) I(o, a);
    S(o, G_SQRT); I(o, b);
}
/* exact square root of an integer if possible: prints e.g. 2√5; returns 0 if n is not a small integer */
U static int SQRTX(Out *o, real n)
{
    int32_t a, b;
    if (!is_int(n) || n < 0 || n > 1e8L) return 0;
    simplify_root((int32_t)(n + 0.5L), 2, &a, &b);
    RAD(o, a, b);
    return b != 1;
}
U static void LIST(Out *o, const char *label, const real *r, int n)
{
    int i;
    nl(o); S(o, label); S(o, "\t");
    if (n == 0) S(o, "none");
    for (i = 0; i < n; i++) { if (i) S(o, ", "); Q6(o, r[i]); }
}
U static real absr(real x) { return x < 0 ? -x : x; }
/* y = mx + b */
U static void LINE(Out *o, const char *label, real m, real b)
{
    char t[24];
    m = clean(m); b = clean(b);
    nl(o); S(o, label); S(o, "\t"); S(o, "y = ");
    if (m != 0) {
        if (m == -1) S(o, "-");
        else if (m != 1) {
            num_nice(m, t);
            if (strchr(t, '/')) { S(o, "("); S(o, t); S(o, ")"); } else S(o, t);
        }
        S(o, "x");
        if (b != 0) { S(o, b > 0 ? " + " : " - "); Q(o, absr(b)); }
    } else Q(o, b);
}
#endif
