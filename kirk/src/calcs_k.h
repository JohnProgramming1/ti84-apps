/* KIRK calculus tools. Every tool starts with begin(), which empties the node pool. */
#include "sym.h"

#define PIL 3.14159265358979323846L
#define EL  2.71828182845904523536L
#define C_DOT ((char)0214)

static void begin(void) { sym_reset(); sym_var = 'x'; }
static real fx(int n, real x) { return sym_eval(n, x, 0); }
static int D(int n) { return sym_simp(sym_diff(n, N_X)); }
static int getf(const In *in, int i, int vars, Out *o)
{
    int n = sym_parse(in->txt[i], vars);
    if (n < 0) MSG(o, serr ? "That expression is too long" : "Could not read that expression");
    return n;
}
static int need(const In *in, int n, Out *o)
{
    int i;
    for (i = 0; i < n; i++)
        if (in->blank[i]) { MSG(o, "Fill in the boxes above"); return 0; }
    return 1;
}
static void sapp(char *b, const char *s, int max)
{
    int n = (int)strlen(b);
    while (*s && n < max - 1) b[n++] = *s++;
    b[n] = 0;
}
static int big(real v) { return v == v && fabsl(v) > 1e300L; }

/* exact form of a decimal: 3/4, 2π/3, 3√2/2, ln(5), e/2 */
static int nice_exact(real x, char *buf, real tol)
{
    int32_t p, q;
    char *w = buf;
    real ax = fabsl(x);
    buf[0] = 0;
    if (is_bad(x) || x == 0) return 0;
    if (num_frac2(x, 1000, tol, &p, &q)) {
        if (q == 1) return 0;
        num_nice((real)p / q, buf);
        return 1;
    }
    if (num_frac2(x / PIL, 360, tol, &p, &q)) {
        if (p < 0) { *w++ = '-'; p = -p; }
        if (p != 1) w = put_int(w, p);
        *w++ = C_PI;
        if (q != 1) { *w++ = '/'; w = put_int(w, q); }
        *w = 0;
        return 1;
    }
    if (num_frac2(x * x, 200, tol, &p, &q) && ax < 1e4L) {
        int32_t o, in;
        int64_t pq = (int64_t)p * q;
        if (pq > 0 && pq < 2000000000LL) {
            simplify_root((int32_t)pq, 2, &o, &in);
            if (in > 1) {
                int32_t g = (int32_t)gcd64(o, q), oo = o / g, qq = q / g;
                if (x < 0) *w++ = '-';
                if (oo != 1) w = put_int(w, oo);
                *w++ = C_SQRT; w = put_int(w, in);
                if (qq != 1) { *w++ = '/'; w = put_int(w, qq); }
                *w = 0;
                return 1;
            }
        }
    }
    if (ax > 0.01L && ax < 40 && num_frac2(expl(x), 60, tol, &p, &q) && p != q) {
        sapp(buf, "ln(", 32);
        num_nice((real)p / q, buf + 3);
        sapp(buf, ")", 32);
        return 1;
    }
    if (num_frac2(x / EL, 12, tol, &p, &q)) {
        if (p < 0) { *w++ = '-'; p = -p; }
        if (p != 1) w = put_int(w, p);
        *w++ = 'e';
        if (q != 1) { *w++ = '/'; w = put_int(w, q); }
        *w = 0;
        return 1;
    }
    return 0;
}
static void fmtd(real x, char *t)
{
    if (big(x)) { t[0] = 0; sapp(t, x > 0 ? G_INF : "-" G_INF, 8); return; }
    num_fmt(clean(x), kit_dig, t);
}
/* short form for points and intervals */
static void SH(real x, char *t)
{
    x = clean(x);
    if (is_int(x)) { put_int(t, (int64_t)(x < 0 ? x - 0.5L : x + 0.5L)); return; }
    {   /* a short exact decimal like 0.1 or 2.5 */
        real back;
        num_fmt(x, 6, t);
        if (strlen(t) <= 6 && expr_eval(t, 0, 0, &back) && fabsl(back - x) <= 1e-12L * (1 + fabsl(x))) return;
    }
    if (nice_exact(x, t, 1e-10L) && strlen(t) <= 8) return;
    num_fmt(x, 5, t);
}
static void SHF(real x, char *t)
{
    int32_t p, q;
    x = clean(x);
    if (num_frac2(x, 1000, 1e-10L, &p, &q)) { num_nice((real)p / q, t); return; }
    SH(x, t);
}
static void VALT(Out *o, const char *label, real x, real tol)
{
    char d[24], e[32];
    nl(o); S(o, label); S(o, "\t");
    if (x != x) { S(o, "undefined"); return; }
    fmtd(x, d); S(o, d);
    if (!big(x) && nice_exact(x, e, tol) && o->pos + 3 + (int)strlen(e) <= 40) { S(o, " = "); S(o, e); }
}
static void VAL(Out *o, const char *label, real x) { VALT(o, label, x, 1e-10L); }

/* long text: breaks before + and -, then after a dot, then anywhere */
static void wraptext(Out *o, const char *label, const char *s)
{
    nl(o); S(o, label); S(o, " ");
    while (*s && o->n < OUTL) {
        int room = 39 - o->pos, n = (int)strlen(s), cut = room, j;
        char t[44];
        if (n <= room) { S(o, s); break; }
        for (j = room; j > room / 3; j--) if (s[j] == ' ' && (s[j + 1] == '+' || s[j + 1] == '-')) { cut = j; break; }
        if (j <= room / 3)
            for (j = room; j > room / 3; j--) if (s[j - 1] == C_DOT || s[j - 1] == '/' || s[j] == ' ') { cut = j; break; }
        memcpy(t, s, (size_t)cut); t[cut] = 0;
        S(o, t);
        s += cut;
        while (*s == ' ') s++;
        nl(o); S(o, "    ");
    }
}
static void EXPR(Out *o, const char *label, int n)
{
    static char b[300];   /* static: keeps the small CE stack free */
    sym_print(n, b, sizeof b);
    wraptext(o, label, b);
}
/* "f'(2)" style label */
static void atlab(char *lab, const char *pre, real a, const char *post)
{
    char t[24];
    lab[0] = 0;
    sapp(lab, pre, 32); SH(a, t); sapp(lab, t, 32); sapp(lab, post, 32);
}
/* y = m(x - a) + b text, and y = mx + c */
static void line_text(char *b, real m, real c)
{
    char t[24];
    m = clean(m); c = clean(c);
    b[0] = 0;
    sapp(b, "y = ", 64);
    if (m != 0) {
        if (m == -1) sapp(b, "-", 64);
        else if (m != 1) { SHF(m, t); if (strchr(t, '/')) { sapp(b, "(", 64); sapp(b, t, 64); sapp(b, ")", 64); } else sapp(b, t, 64); }
        sapp(b, "x", 64);
        if (c != 0) { sapp(b, c > 0 ? " + " : " - ", 64); SHF(fabsl(c), t); sapp(b, t, 64); }
    } else { SHF(c, t); sapp(b, t, 64); }
}
static void LINEOUT(Out *o, const char *label, real m, real c)
{
    char b[64];
    line_text(b, m, c);
    nl(o); S(o, label); S(o, "\t"); S(o, b);
}

/* ---------------- roots of F on [a, b] ---------------- */
#define MAXR 16
static int nroot;
static void addroot(real *r, int max, real x)
{
    int i, j;
    for (i = 0; i < nroot; i++) if (fabsl(r[i] - x) <= 1e-7L * (1 + fabsl(x))) return;
    if (nroot >= max) return;
    for (i = 0; i < nroot && r[i] < x; i++) ;
    for (j = nroot; j > i; j--) r[j] = r[j - 1];
    r[i] = x;
    nroot++;
}
static real snap(int F, real x)
{
    int32_t p, q;
    real best = x, fb = fabsl(fx(F, x)), c, fc;
    if (num_frac2(x, 100, 1e-7L, &p, &q)) {
        c = (real)p / q; fc = fabsl(fx(F, c));
        if (fc == fc && fc <= 10 * fb + 1e-12L) { best = c; fb = fc; }
    }
    if (num_frac2(x / PIL, 12, 1e-7L, &p, &q)) {
        c = PIL * p / q; fc = fabsl(fx(F, c));
        if (fc == fc && fc <= 10 * fb + 1e-12L) best = c;
    }
    return best;
}
/* poles (sign changes through a blow-up) go in pol when it is not 0 */
static int roots2(int F, real a, real b, real *r, int max, real *pol, int *npol)
{
    int i, N = 240, k, havepp = 0;
    real h = (b - a) / N, xp = a, fp = fx(F, a), xpp = a, fpp = 0, scale = 0;
    nroot = 0;
    if (npol) *npol = 0;
    for (i = 0; i <= N; i += 6) {
        real v = fx(F, a + h * i);
        if (!is_bad(v) && fabsl(v) > scale) scale = fabsl(v);
    }
    if (scale == 0) {
        int defined = 0;
        for (i = 0; i <= N; i += 6) if (!is_bad(fx(F, a + h * i))) defined = 1;
        return defined ? -1 : 0;                   /* -1: zero everywhere */
    }
    if (!is_bad(fp) && fp == 0) addroot(r, max, a);
    for (i = 1; i <= N; i++) {
        real x = a + h * i, v = fx(F, x);
        if (i == N) x = b;
        if (!is_bad(v) && v == 0) addroot(r, max, x);
        else if (!is_bad(v) && !is_bad(fp) && fp != 0 && (fp < 0) != (v < 0)) {
            real lo = xp, hi = x, flo = fp, m, fm;
            for (k = 0; k < 64; k++) {
                m = (lo + hi) / 2; fm = fx(F, m);
                if (is_bad(fm)) break;
                if ((fm < 0) == (flo < 0)) { lo = m; flo = fm; } else hi = m;
            }
            m = (lo + hi) / 2; fm = fx(F, m);
            if (!is_bad(fm) && fabsl(fm) <= 1e-6L * (fabsl(fp) + fabsl(v)) + 1e-12L) addroot(r, max, m);
            else if (pol && *npol < MAXR) pol[(*npol)++] = m;
        } else if (havepp && !is_bad(v) && !is_bad(fp) && !is_bad(fpp) && fabsl(fp) < fabsl(fpp) &&
                   fabsl(fp) <= fabsl(v) && (fpp < 0) == (fp < 0) && (fp < 0) == (v < 0)) {
            real lo = xpp, hi = x, m;
            for (k = 0; k < 90; k++) {
                real m1 = lo + (hi - lo) / 3, m2 = hi - (hi - lo) / 3;
                if (fabsl(fx(F, m1)) < fabsl(fx(F, m2))) hi = m2; else lo = m1;
            }
            m = (lo + hi) / 2;
            if (fabsl(fx(F, m)) <= 1e-9L * scale) addroot(r, max, m);
        }
        if (is_bad(v) && !is_bad(fp) && i < N) {          /* one bad point (like x = 0 for 1/x): look past it */
            real x2 = a + h * (i + 1), v2 = fx(F, x2);
            if (!is_bad(v2) && fp != 0 && v2 != 0 && (fp < 0) != (v2 < 0)) {
                real lo = xp, hi = x2, flo = fp, m, fm;
                for (k = 0; k < 64; k++) {
                    m = (lo + hi) / 2; fm = fx(F, m);
                    if (is_bad(fm)) break;
                    if ((fm < 0) == (flo < 0)) { lo = m; flo = fm; } else hi = m;
                }
                m = (lo + hi) / 2; fm = fx(F, m);
                if (!is_bad(fm) && fabsl(fm) <= 1e-6L * (fabsl(fp) + fabsl(v2)) + 1e-12L) addroot(r, max, m);
                else if (pol && *npol < MAXR) pol[(*npol)++] = x;
            }
            continue;                                   /* keep the last good point */
        }
        xpp = xp; fpp = fp; havepp = 1;
        xp = x; fp = v;
    }
    for (i = 0; i < nroot; i++) r[i] = snap(F, r[i]);
    return nroot;
}
static int roots(int F, real a, real b, real *r, int max) { return roots2(F, a, b, r, max, 0, 0); }

/* comma list of short numbers, wrapping */
static void LISTX(Out *o, const char *label, const real *r, int n)
{
    int i;
    char t[24];
    nl(o); S(o, label); S(o, "\t");
    if (n <= 0) { S(o, "none"); return; }
    for (i = 0; i < n; i++) {
        SH(r[i], t);
        if (i) S(o, ", ");
        if (o->pos + (int)strlen(t) > 39) { nl(o); S(o, "    "); }
        S(o, t);
    }
}

/* ---------------- integration (numeric) ---------------- */
static real gl(int f, real a, real b, int m)
{
    static const real gx[5] = {0, 0.5384693101056831L, -0.5384693101056831L, 0.9061798459386640L, -0.9061798459386640L};
    static const real gw[5] = {0.5688888888888889L, 0.4786286704993665L, 0.4786286704993665L, 0.2369268850561891L, 0.2369268850561891L};
    real h = (b - a) / m, s = 0;
    int i, j;
    for (i = 0; i < m; i++) {
        real c = a + h * (i + 0.5L);
        for (j = 0; j < 5; j++) s += gw[j] * fx(f, c + h / 2 * gx[j]);
    }
    return s * h / 2;
}
static real integral(int f, real a, real b, int *approx)
{
    real i1 = gl(f, a, b, 12), i2 = gl(f, a, b, 40);
    if (approx) *approx = !(fabsl(i2 - i1) <= 1e-9L * (1 + fabsl(i2)));
    return i2;
}
/* integral of |f| on [a, b], split where f changes sign */
static real abs_integral(int f, real a, real b, int *approx)
{
    real tot = 0, lo = a;
    static real r[MAXR];   /* static: keeps the small CE stack free */
    int n = roots(f, a, b, r, MAXR), i, ap = 0, t;
    for (i = 0; i <= (n < 0 ? 0 : n); i++) {
        real hi = (i < n) ? r[i] : b;
        if (hi > lo) { tot += fabsl(integral(f, lo, hi, &t)); ap |= t; lo = hi; }
    }
    if (approx) *approx = ap;
    return tot;
}
static int defined_on(int f, real a, real b)
{
    int i;
    for (i = 0; i <= 200; i++) if (is_bad(fx(f, a + (b - a) * i / 200))) return 0;
    return 1;
}
static int interval(const In *in, int ia, int ib, real *a, real *b, real da, real db, Out *o)
{
    *a = in->blank[ia] ? da : in->v[ia];
    *b = in->blank[ib] ? db : in->v[ib];
    if (*b <= *a) { MSG(o, "The right end must be larger"); return 0; }
    return 1;
}

/* ================= Derivatives ================= */
static void f_deriv(const In *in, Out *o)
{
    int f, d;
    char lab[32];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    d = D(f);
    EXPR(o, "f'(x) =", d);
    if (!in->blank[1]) {
        real a = in->v[1];
        atlab(lab, "f(", a, ")"); VAL(o, lab, fx(f, a));
        atlab(lab, "f'(", a, ")"); VAL(o, lab, fx(d, a));
    }
}
static void f_higher(const In *in, Out *o)
{
    int f, d1, d2, d3;
    char lab[32];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    d1 = D(f); d2 = D(d1); d3 = D(d2);
    EXPR(o, "f'(x) =", d1);
    EXPR(o, "f''(x) =", d2);
    EXPR(o, "f'''(x) =", d3);
    if (!in->blank[1]) {
        real a = in->v[1];
        atlab(lab, "f'(", a, ")"); VAL(o, lab, fx(d1, a));
        atlab(lab, "f''(", a, ")"); VAL(o, lab, fx(d2, a));
        atlab(lab, "f'''(", a, ")"); VAL(o, lab, fx(d3, a));
    }
}
static void f_tangent(const In *in, Out *o)
{
    int f, d;
    real a = in->v[1], y0, m;
    char t[24], t2[24];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    d = D(f);
    y0 = fx(f, a); m = fx(d, a);
    if (is_bad(y0) || is_bad(m)) { MSG(o, "f or f' is undefined at that x"); return; }
    SH(a, t); SH(y0, t2);
    nl(o); S(o, "Point\t("); S(o, t); S(o, ", "); S(o, t2); S(o, ")");
    VAL(o, "Slope f'(a)", m);
    LINEOUT(o, "Tangent", m, y0 - m * a);
    if (clean(m) == 0) { nl(o); S(o, "Normal\tx = "); S(o, t); }
    else LINEOUT(o, "Normal", -1 / m, y0 + a / m);
    nl(o); S(o, "Point-slope\ty - "); S(o, t2); S(o, " = m(x - "); S(o, t); S(o, ")");
}
static void f_implicit(const In *in, Out *o)
{
    int l, r, F, fxn, fyn, dy;
    begin();
    if ((l = getf(in, 0, V_X | V_Y, o)) < 0 || (r = getf(in, 1, V_X | V_Y, o)) < 0) return;
    F = sym_mk(N_SUB, l, r);
    fxn = sym_simp(sym_diff(F, N_X));
    fyn = sym_simp(sym_diff(F, N_Y));
    dy = sym_simp(sym_mk(N_NEG, sym_mk(N_DIV, fxn, fyn), 0));
    EXPR(o, "dy/dx =", dy);
    if (!in->blank[2] && !in->blank[3]) {
        real x0 = in->v[2], y0 = in->v[3], c = sym_eval(F, x0, y0), m = sym_eval(dy, x0, y0);
        real sz = fabsl(sym_eval(l, x0, y0)) + fabsl(sym_eval(r, x0, y0));
        if (is_bad(c) || fabsl(c) > 1e-6L * (1 + sz)) MSG(o, "(that point is not on the curve)");
        if (is_bad(m)) { MSG(o, "Slope is undefined there (vertical)"); return; }
        VAL(o, "Slope there", m);
        LINEOUT(o, "Tangent", m, y0 - m * x0);
    } else if (in->blank[2] != in->blank[3]) MSG(o, "Fill in both x and y for a slope");
}
static void f_inverse(const In *in, Out *o)
{
    int f, d, F, n;
    real a, s;
    static real r[MAXR];   /* static: keeps the small CE stack free */
    char lab[32];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 2, o)) return;
    d = D(f);
    F = sym_mk(N_SUB, f, sym_num(in->v[1]));
    n = roots(F, -50, 50, r, MAXR);
    if (n <= 0) { MSG(o, "f(x) never equals that value"); MSG(o, "(searched x from -50 to 50)"); return; }
    a = r[0];
    atlab(lab, "a, f(a)=", in->v[1], ""); VAL(o, lab, a);
    s = fx(d, a);
    VAL(o, "f'(a)", s);
    if (clean(s) == 0) { MSG(o, "f'(a) = 0: the inverse has a vertical tangent"); return; }
    atlab(lab, "(f^-1)'(", in->v[1], ")"); VAL(o, lab, 1 / s);
    MSG(o, "(f^-1)'(b) = 1 / f'(a)");
    if (n > 1) MSG(o, "(f is not one-to-one: other a's exist)");
}
static void f_dtable(const In *in, Out *o)
{
    const real *x = in->list[0], *y = in->list[1];
    int n = in->ln[0], i;
    real c = in->v[2];
    if (n != in->ln[1] || n < 2) { MSG(o, "Need 2+ values, same count in each"); return; }
    for (i = 0; i < n; i++) if (fabsl(x[i] - c) <= 1e-12L * (1 + fabsl(c))) break;
    if (i < n) {
        if (i > 0 && i < n - 1) {
            VAL(o, "Centered", (y[i + 1] - y[i - 1]) / (x[i + 1] - x[i - 1]));
            MSG(o, "(uses the points on each side: best)");
        }
        if (i > 0) VAL(o, "From the left", (y[i] - y[i - 1]) / (x[i] - x[i - 1]));
        if (i < n - 1) VAL(o, "From the right", (y[i + 1] - y[i]) / (x[i + 1] - x[i]));
        return;
    }
    for (i = 0; i < n - 1; i++)
        if ((x[i] < c && c < x[i + 1]) || (x[i] > c && c > x[i + 1])) {
            VAL(o, "f'(c) " G_APX, (y[i + 1] - y[i]) / (x[i + 1] - x[i]));
            MSG(o, "(slope of the interval around c)");
            return;
        }
    MSG(o, "c is outside the table");
}

/* ================= Using derivatives ================= */
#define MAXB 64
/* where the sign of d can change: its zeros, its poles, and where it is undefined */
static int breakpoints(int d, real a, real b, const real *r, int n, const real *pol, int np, real *bp)
{
    int nb = 0, i, j, N = 480, inbad = 0;
    real h = (b - a) / N, lastbad = a;
    bp[nb++] = a;
    for (i = 0; i < n; i++) if (r[i] > a && r[i] < b) bp[nb++] = r[i];
    for (i = 0; i < np; i++) if (pol[i] > a && pol[i] < b) bp[nb++] = pol[i];
    for (i = 1; i < N && nb < MAXB - 2; i++) {
        real x = a + h * i;
        int bad = is_bad(fx(d, x));
        if (bad && !inbad) { bp[nb++] = x; inbad = 1; }
        if (!bad && inbad) { if (lastbad != bp[nb - 1] && nb < MAXB - 2) bp[nb++] = lastbad; inbad = 0; }
        if (bad) lastbad = x;
    }
    bp[nb++] = b;
    for (i = 1; i < nb; i++) for (j = i; j > 0 && bp[j - 1] > bp[j]; j--) { real t = bp[j]; bp[j] = bp[j - 1]; bp[j - 1] = t; }
    for (i = 1, j = 1; i < nb; i++) if (bp[i] - bp[j - 1] > 1e-9L * (1 + fabsl(bp[i]))) bp[j++] = bp[i];
    return j;
}
/* list the stretches where d > 0 (pos) or d < 0, never joining across a point where f is undefined */
static void runs(Out *o, const char *label, int f, int d, const real *bp, int nb, int pos)
{
    int k, first = 1, open = 0;
    real st = 0;
    char t[24], u[24], seg[56];
    nl(o); S(o, label); S(o, " ");
    for (k = 0; k + 1 < nb; k++) {
        real m = fx(d, (bp[k] + bp[k + 1]) / 2);
        int ok = !is_bad(m) && (pos ? m > 0 : m < 0), close;
        if (ok && !open) { st = bp[k]; open = 1; }
        if (!open) continue;
        close = !ok || k + 2 == nb || is_bad(fx(f, bp[k + 1]));
        if (close) {
            real en = ok ? bp[k + 1] : bp[k];
            seg[0] = 0;
            SH(st, t); SH(en, u);
            sapp(seg, first ? "(" : ", (", 56); sapp(seg, t, 56); sapp(seg, ", ", 56); sapp(seg, u, 56); sapp(seg, ")", 56);
            if (o->pos + (int)strlen(seg) > 39) { nl(o); S(o, "    "); }
            S(o, seg);
            first = 0; open = 0;
        }
    }
    if (first) S(o, "nowhere");
}
static void f_incdec(const In *in, Out *o)
{
    int f, d, n, np = 0, i, nb = 0, bad_f = 0, inc_any = 0, dec_any = 0;
    real a, b, h, del, hiv = 0, lov = 0, hix = 0, lox = 0;
    static real r[MAXR], pol[MAXR], bp[MAXB];   /* static: keeps the small CE stack free */
    int havehl = 0;
    char t[24], lab[32];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!interval(in, 1, 2, &a, &b, -10, 10, o)) return;
    d = D(f);
    EXPR(o, "f'(x) =", d);
    n = roots2(d, a, b, r, MAXR, pol, &np);
    if (n < 0) { MSG(o, "f' is 0 everywhere: f is constant"); return; }
    h = (b - a) / 240; del = h / 8;
    /* critical points: zeros of f', and poles of f' where f is defined */
    for (i = 0; i < np; i++) {
        real fv = fx(f, pol[i]);
        if (!is_bad(fv) && fabsl(fv) < 1e6L && n < MAXR) addroot(r, MAXR, pol[i]), n = nroot;
        else bad_f = 1;
    }
    if (n == 0) MSG(o, "No critical points in the interval");
    for (i = 0; i < n; i++) {
        real l = fx(d, r[i] - del), rr = fx(d, r[i] + del), fv = fx(f, r[i]);
        const char *kind = (l > 0 && rr < 0) ? "rel max" : (l < 0 && rr > 0) ? "rel min" : "no change";
        atlab(lab, "x = ", r[i], "");
        SH(fv, t);
        nl(o); S(o, lab); S(o, "\t"); S(o, kind);
        if (!is_bad(fv)) { S(o, ", f = "); S(o, t); }
        if (is_bad(fx(d, r[i]))) S(o, " (f' undef)");
    }
    nb = breakpoints(d, a, b, r, n, pol, np, bp);
    runs(o, "Increasing:", f, d, bp, nb, 1);
    runs(o, "Decreasing:", f, d, bp, nb, 0);
    (void)inc_any; (void)dec_any;
    /* absolute extrema on the closed interval */
    if (!bad_f && defined_on(f, a, b)) {
        static real cand[MAXR + 2];   /* static: keeps the small CE stack free */
        int nc = 0;
        cand[nc++] = a; cand[nc++] = b;
        for (i = 0; i < n; i++) cand[nc++] = r[i];
        for (i = 0; i < nc; i++) {
            real v = fx(f, cand[i]);
            if (is_bad(v)) continue;
            if (!havehl || v > hiv) { hiv = v; hix = cand[i]; }
            if (!havehl || v < lov) { lov = v; lox = cand[i]; }
            havehl = 1;
        }
        if (havehl) {
            SH(hix, t); nl(o); S(o, "Abs max\t"); { char u[24]; SH(hiv, u); S(o, u); } S(o, " at x = "); S(o, t);
            SH(lox, t); nl(o); S(o, "Abs min\t"); { char u[24]; SH(lov, u); S(o, u); } S(o, " at x = "); S(o, t);
        }
    } else MSG(o, "f undefined in [a, b]: no abs max/min");
}
static void f_concave(const In *in, Out *o)
{
    int f, d1, d2, n, i, nb = 0, np = 0;
    real a, b, del;
    static real r[MAXR], pol[MAXR], bp[MAXB];   /* static: keeps the small CE stack free */
    char t[24], lab[32];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!interval(in, 1, 2, &a, &b, -10, 10, o)) return;
    d1 = D(f); d2 = D(d1);
    EXPR(o, "f''(x) =", d2);
    n = roots2(d2, a, b, r, MAXR, pol, &np);
    if (n < 0) { MSG(o, "f'' is 0 everywhere: f is a line"); return; }
    del = (b - a) / 240 / 8;
    {
        int shown = 0;
        for (i = 0; i < n; i++) {
            real l = fx(d2, r[i] - del), rr = fx(d2, r[i] + del), fv = fx(f, r[i]);
            if (is_bad(fv) || (l > 0) == (rr > 0)) continue;
            atlab(lab, "x = ", r[i], "");
            SH(fv, t);
            nl(o); S(o, lab); S(o, "\tinflection, f = "); S(o, t);
            shown = 1;
        }
        if (!shown) MSG(o, "No inflection points in the interval");
    }
    nb = breakpoints(d2, a, b, r, n, pol, np, bp);
    runs(o, "Concave up:", f, d2, bp, nb, 1);
    runs(o, "Concave down:", f, d2, bp, nb, 0);
}
static void f_mvt(const In *in, Out *o)
{
    int f, d, F, n, i, k = 0, np = 0;
    real a = in->v[1], b = in->v[2], fa, fb, m;
    static real r[MAXR], c[MAXR], pol[MAXR];   /* static: keeps the small CE stack free */
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 3, o)) return;
    if (b <= a) { MSG(o, "b must be larger than a"); return; }
    d = D(f);
    fa = fx(f, a); fb = fx(f, b);
    if (is_bad(fa) || is_bad(fb)) { MSG(o, "f is undefined at an endpoint"); return; }
    m = (fb - fa) / (b - a);
    VAL(o, "Secant slope", m);
    EXPR(o, "f'(x) =", d);
    F = sym_mk(N_SUB, d, sym_num(m));
    n = roots2(F, a, b, r, MAXR, pol, &np);
    if (n < 0) { MSG(o, "f'(x) equals the slope everywhere"); return; }
    for (i = 0; i < n; i++) if (r[i] > a + 1e-9L * (1 + fabsl(a)) && r[i] < b - 1e-9L * (1 + fabsl(b))) c[k++] = r[i];
    LISTX(o, "c =", c, k);
    if (!defined_on(f, a, b) || np > 0 || !defined_on(d, a + (b - a) / 1000, b - (b - a) / 1000))
        MSG(o, "f is not smooth on [a, b]: MVT may fail");
    else if (clean(m) == 0) MSG(o, "f(a) = f(b): this is Rolle's theorem");
}
static void f_linapprox(const In *in, Out *o)
{
    int f, d, d2;
    real a = in->v[1], x1 = in->v[2], fa, m, L, act, cc;
    char b[64];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 3, o)) return;
    d = D(f); d2 = D(d);
    fa = fx(f, a); m = fx(d, a);
    if (is_bad(fa) || is_bad(m)) { MSG(o, "f or f' is undefined at a"); return; }
    line_text(b, m, fa - m * a);
    b[0] = 'L'; b[1] = '(';
    { char c2[64]; c2[0] = 0; sapp(c2, "L(x) = ", 64); sapp(c2, b + 4, 64); nl(o); S(o, c2); }
    L = fa + m * (x1 - a);
    act = fx(f, x1);
    VAL(o, "L(x)", L);
    VAL(o, "Actual f(x)", act);
    if (!is_bad(act)) VAL(o, "Error", act - L);
    cc = fx(d2, a);
    if (!is_bad(cc) && clean(cc) != 0)
        MSG(o, cc > 0 ? "f'' > 0 (concave up): L underestimates" : "f'' < 0 (concave down): L overestimates");
}
static void f_newton(const In *in, Out *o)
{
    int f, d, i, n = in->blank[2] ? 5 : (int)(in->v[2] + 0.5L);
    real x = in->v[1];
    char lab[16], t[24];
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (in->blank[1]) { MSG(o, "Fill in a starting guess"); return; }
    if (n < 1 || n > 20) { MSG(o, "Steps: 1 to 20"); return; }
    d = D(f);
    EXPR(o, "f'(x) =", d);
    for (i = 1; i <= n; i++) {
        real fv = fx(f, x), dv = fx(d, x);
        if (is_bad(fv) || is_bad(dv) || dv == 0) { MSG(o, "f'(x) = 0 or undefined: stopped"); return; }
        x = x - fv / dv;
        lab[0] = 0; sapp(lab, "x", 16); put_int(t, i); sapp(lab, t, 16);
        nl(o); S(o, lab); S(o, "\t"); num_fmt(clean(x), 10, t); S(o, t);
    }
    VAL(o, "f at that x", fx(f, x));
}
static void f_motion(const In *in, Out *o)
{
    int s, v, a;
    begin();
    sym_var = 't';
    if ((s = getf(in, 0, V_T, o)) < 0) return;
    v = D(s); a = D(v);
    EXPR(o, "v(t) =", v);
    EXPR(o, "a(t) =", a);
    if (!in->blank[1]) {
        real t = in->v[1], vv = fx(v, t), aa = fx(a, t);
        char lab[32];
        atlab(lab, "s(", t, ")"); VAL(o, lab, fx(s, t));
        atlab(lab, "v(", t, ")"); VAL(o, lab, vv);
        atlab(lab, "a(", t, ")"); VAL(o, lab, aa);
        VAL(o, "Speed |v|", fabsl(vv));
        MSG(o, clean(vv) == 0 ? "At rest at that moment" : clean(aa) == 0 ? "Not speeding up or slowing down" :
               (vv > 0) == (aa > 0) ? "Speeding up (v and a same sign)" : "Slowing down (v and a opposite)");
    }
    if (!in->blank[2] && in->v[2] > 0) {
        real T = in->v[2], dist = 0, prev = 0;
        static real r[MAXR], turn[MAXR];   /* static: keeps the small CE stack free */
        int n = roots(v, 0, T, r, MAXR), i, k = 0;
        for (i = 0; i < n; i++) {
            real del = T / 2000;
            if (r[i] > 0 && r[i] < T && (fx(v, r[i] - del) > 0) != (fx(v, r[i] + del) > 0)) turn[k++] = r[i];
        }
        LISTX(o, "Turns at t =", turn, k);
        for (i = 0; i <= k; i++) {
            real nx = i < k ? turn[i] : T;
            dist += fabsl(fx(s, nx) - fx(s, prev));
            prev = nx;
        }
        VAL(o, "Distance 0 to T", dist);
        VAL(o, "Displacement", fx(s, T) - fx(s, 0));
    }
}

/* ================= Limits ================= */
enum { L_FIN, L_PINF, L_NINF, L_DNE };
static real snapL(real L, real tol)
{
    int32_t p, q;
    if (num_frac2(L, 100, tol, &p, &q)) return (real)p / q;
    if (num_frac2(L / PIL, 24, tol, &p, &q)) return PIL * p / q;
    if (num_frac2(L / EL, 12, tol, &p, &q)) return EL * p / q;
    if (num_frac2(L * L, 100, tol, &p, &q) && L * L > 0) return (L < 0 ? -1 : 1) * sqrtl((real)p / q);
    if (num_frac2(L, 1000, tol * 1e-3L, &p, &q)) return (real)p / q;
    return L;
}
static int side_lim(int f, real a, int dir, real *L)
{
    static const real hs[6] = {1e-2L, 1e-3L, 1e-4L, 1e-5L, 1e-6L, 1e-7L};
    real v[6], d1, d2;
    int i;
    for (i = 0; i < 6; i++) v[i] = fx(f, a + dir * hs[i] * (1 + fabsl(a) * 0));
    if (v[3] == v[3] && v[4] == v[4] && v[5] == v[5] && fabsl(v[5]) > 1e6L &&
        fabsl(v[5]) >= fabsl(v[4]) && fabsl(v[4]) >= fabsl(v[3]) && (v[5] > 0) == (v[4] > 0) && (v[4] > 0) == (v[3] > 0))
        return v[5] > 0 ? L_PINF : L_NINF;
    if (is_bad(v[1]) || is_bad(v[2]) || is_bad(v[3])) return L_DNE;
    d1 = fabsl(v[2] - v[1]); d2 = fabsl(v[3] - v[2]);
    if (d1 <= 1e-2L * (1 + fabsl(v[2])) && d2 <= d1 * 0.5L + 1e-9L * (1 + fabsl(v[3]))) {
        *L = snapL((10 * v[3] - v[2]) / 9, 1e-6L);
        return L_FIN;
    }
    return L_DNE;
}
static int inf_lim(int f, int dir, real *L)
{
    real v[8];
    int i;
    for (i = 0; i < 8; i++) v[i] = fx(f, dir * powl(10.0L, i + 1));
    if (v[7] == v[7] && v[6] == v[6] && v[5] == v[5] && fabsl(v[7]) > 1e6L && fabsl(v[7]) >= fabsl(v[6]) &&
        fabsl(v[6]) >= fabsl(v[5]) && (v[7] > 0) == (v[6] > 0) && (v[6] > 0) == (v[5] > 0))
        return v[7] > 0 ? L_PINF : L_NINF;
    if (is_bad(v[5]) || is_bad(v[6]) || is_bad(v[7])) return L_DNE;
    if (fabsl(v[7] - v[6]) <= 1e-5L * (1 + fabsl(v[7])) && fabsl(v[6] - v[5]) <= 1e-3L * (1 + fabsl(v[6]))) {
        *L = snapL(v[7], 1e-5L);
        return L_FIN;
    }
    return L_DNE;
}
static void LIMV(Out *o, const char *label, int kind, real L)
{
    if (kind == L_FIN) VALT(o, label, L, 1e-9L);
    else LS(o, label, kind == L_PINF ? G_INF : kind == L_NINF ? "-" G_INF : "does not exist");
}
static int two_sided(int f, real a, real *L, int *kl, int *kr, real *Ll, real *Lr)
{
    *kl = side_lim(f, a, -1, Ll);
    *kr = side_lim(f, a, 1, Lr);
    if (*kl == *kr && (*kl != L_FIN || fabsl(*Ll - *Lr) <= 1e-6L * (1 + fabsl(*Ll)))) { *L = *Ll; return *kl; }
    return L_DNE;
}
static void f_limit(const In *in, Out *o)
{
    int f, kl, kr, k;
    real a = in->v[1], L = 0, Ll = 0, Lr = 0, fa;
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (in->blank[1]) { MSG(o, "Fill in the x value to approach"); return; }
    k = two_sided(f, a, &L, &kl, &kr, &Ll, &Lr);
    LIMV(o, "From the left", kl, Ll);
    LIMV(o, "From the right", kr, Lr);
    LIMV(o, "Limit", k, L);
    fa = fx(f, a);
    if (is_bad(fa)) LS(o, "f(a)", "undefined"); else VAL(o, "f(a)", fa);
    if (k == L_FIN && !is_bad(fa) && fabsl(fa - L) <= 1e-6L * (1 + fabsl(L))) MSG(o, "Continuous at x = a");
    else if (k == L_FIN) MSG(o, "Removable discontinuity (a hole)");
    else if (kl == L_FIN && kr == L_FIN) MSG(o, "Jump discontinuity (sides differ)");
    else if (kl == L_PINF || kl == L_NINF || kr == L_PINF || kr == L_NINF) MSG(o, "Infinite discontinuity: vert. asymptote");
    else MSG(o, "No limit: f does not settle down");
}
static void f_liminf(const In *in, Out *o)
{
    int f, kp, kn;
    real Lp = 0, Ln = 0;
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    kp = inf_lim(f, 1, &Lp);
    kn = inf_lim(f, -1, &Ln);
    LIMV(o, "lim x" G_ARROW G_INF, kp, Lp);
    LIMV(o, "lim x" G_ARROW "-" G_INF, kn, Ln);
    if (kp == L_FIN || kn == L_FIN) {
        char t[24];
        nl(o); S(o, "Horiz. asym.\t");
        if (kp == L_FIN) { SH(Lp, t); S(o, "y = "); S(o, t); }
        if (kn == L_FIN && !(kp == L_FIN && fabsl(Lp - Ln) <= 1e-6L * (1 + fabsl(Lp)))) {
            SH(Ln, t); if (kp == L_FIN) S(o, ", "); S(o, "y = "); S(o, t);
        }
    } else MSG(o, "No horizontal asymptote");
}
static int lim_at(int f, int infinity, real a, real *L)
{
    int kl, kr;
    real Ll, Lr;
    if (infinity) return inf_lim(f, 1, L);
    return two_sided(f, a, L, &kl, &kr, &Ll, &Lr);
}
static void f_lhop(const In *in, Out *o)
{
    int f, g, step, infin = in->blank[2], kf, kg, kq;
    real a = in->v[2], Lf = 0, Lg = 0, Lq = 0;
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0 || (g = getf(in, 1, V_X, o)) < 0) return;
    kq = lim_at(sym_mk(N_DIV, f, g), infin, a, &Lq);
    for (step = 0; step < 3; step++) {
        char pf[16] = "f", pg[16] = "g", lab[24];
        int z;
        for (z = 0; z < step; z++) { sapp(pf, "'", 16); sapp(pg, "'", 16); }
        kf = lim_at(f, infin, a, &Lf);
        kg = lim_at(g, infin, a, &Lg);
        lab[0] = 0; sapp(lab, pf, 24); sapp(lab, " " G_ARROW, 24); LIMV(o, lab, kf, Lf);
        lab[0] = 0; sapp(lab, pg, 24); sapp(lab, " " G_ARROW, 24); LIMV(o, lab, kg, Lg);
        if (kf == L_FIN && kg == L_FIN && clean(Lf) == 0 && clean(Lg) == 0) MSG(o, "0/0: take derivatives (L'Hopital)");
        else if ((kf == L_PINF || kf == L_NINF) && (kg == L_PINF || kg == L_NINF)) MSG(o, G_INF "/" G_INF ": take derivatives (L'Hopital)");
        else { MSG(o, step ? "Not indeterminate any more" : "Not 0/0 or " G_INF "/" G_INF ": no L'Hopital"); break; }
        f = D(f); g = D(g);
        sapp(pf, "'(x) =", 16); sapp(pg, "'(x) =", 16);
        EXPR(o, pf, f);
        EXPR(o, pg, g);
    }
    LIMV(o, "Limit of f/g", kq, Lq);
}
static void f_ivt(const In *in, Out *o)
{
    int f, n, F;
    real a = in->v[1], b = in->v[2], k = in->v[3], fa, fb;
    static real r[MAXR];   /* static: keeps the small CE stack free */
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 4, o)) return;
    if (b <= a) { MSG(o, "b must be larger than a"); return; }
    fa = fx(f, a); fb = fx(f, b);
    VAL(o, "f(a)", fa); VAL(o, "f(b)", fb);
    if (!defined_on(f, a, b)) { MSG(o, "f is not continuous on [a, b]: IVT does not apply"); }
    else if ((k - fa) * (k - fb) <= 0) MSG(o, "k is between f(a) and f(b): IVT applies");
    else MSG(o, "k is not between f(a) and f(b)");
    F = sym_mk(N_SUB, f, sym_num(k));
    n = roots(F, a, b, r, MAXR);
    LISTX(o, "f(c) = k at c =", r, n < 0 ? 0 : n);
}

/* ================= Integrals ================= */
static void f_antider(const In *in, Out *o)
{
    int f, n, F;
    static char b[300];   /* static: keeps the small CE stack free */
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    n = sym_simp(f);
    F = sym_integ(n);
    if (F < 0) {
        MSG(o, "No antiderivative found with the");
        MSG(o, "AP rules (power, trig, e^x, ln,");
        MSG(o, "u-substitution, by parts).");
        MSG(o, "Use Definite integral for a number.");
        return;
    }
    sym_print(F, b, sizeof b - 6);
    sapp(b, " + C", sizeof b);
    wraptext(o, "F(x) =", b);
    MSG(o, "(checked: F'(x) = f(x))");
}
static void f_definite(const In *in, Out *o)
{
    int f, n, F, ap, ap2;
    real a = in->v[1], b = in->v[2], I, A;
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 3, o)) return;
    I = integral(f, a, b, &ap);
    n = sym_simp(f);
    F = sym_integ(n);
    if (F >= 0) {
        real e = fx(F, b) - fx(F, a);
        if (!is_bad(e) && fabsl(e - I) <= 1e-6L * (1 + fabsl(I))) { I = e; ap = 0; EXPR(o, "F(x) =", F); }
    }
    if (is_bad(I)) { MSG(o, "f is undefined on part of [a, b]"); return; }
    VALT(o, ap ? "Integral " G_APX : "Integral", I, ap ? 1e-7L : 1e-10L);
    A = a < b ? abs_integral(f, a, b, &ap2) : abs_integral(f, b, a, &ap2);
    if (fabsl(A - fabsl(I)) > 1e-9L * (1 + A)) VALT(o, "Total area", A, 1e-7L);
    if (ap) MSG(o, "(f may blow up: treat as estimate)");
}
static void f_riemann(const In *in, Out *o)
{
    int f, n = (int)(in->v[3] + 0.5L), i;
    real a = in->v[1], b = in->v[2], h, L = 0, R = 0, M = 0, T;
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 4, o)) return;
    if (n < 1 || n > 5000) { MSG(o, "n: 1 to 5000"); return; }
    h = (b - a) / n;
    for (i = 0; i < n; i++) {
        L += fx(f, a + i * h);
        R += fx(f, a + (i + 1) * h);
        M += fx(f, a + (i + 0.5L) * h);
    }
    L *= h; R *= h; M *= h; T = (L + R) / 2;
    VAL(o, "Left sum", L);
    VAL(o, "Right sum", R);
    VAL(o, "Midpoint sum", M);
    VAL(o, "Trapezoid", T);
    VALT(o, "Exact", integral(f, a, b, 0), 1e-8L);
}
static void f_ftc(const In *in, Out *o)
{
    int ft, g, h, r;
    begin();
    if ((ft = getf(in, 0, V_T, o)) < 0 || (g = getf(in, 1, V_X, o)) < 0) return;
    r = sym_mk(N_MUL, sym_subst(ft, g), sym_diff(g, N_X));
    if (!in->blank[2]) {
        if ((h = getf(in, 2, V_X, o)) < 0) return;
        r = sym_mk(N_SUB, r, sym_mk(N_MUL, sym_subst(ft, h), sym_diff(h, N_X)));
    }
    EXPR(o, "d/dx =", sym_simp(r));
    MSG(o, in->blank[2] ? "Rule: f(g(x))" G_DOT "g'(x)" : "Rule: f(g)" G_DOT "g' - f(h)" G_DOT "h'");
}
static void f_itable(const In *in, Out *o)
{
    const real *x = in->list[0], *y = in->list[1];
    int n = in->ln[0], i;
    real L = 0, R = 0, T = 0;
    if (n != in->ln[1] || n < 2) { MSG(o, "Need 2+ values, same count in each"); return; }
    for (i = 0; i + 1 < n; i++) {
        real w = x[i + 1] - x[i];
        L += w * y[i]; R += w * y[i + 1]; T += w * (y[i] + y[i + 1]) / 2;
    }
    VAL(o, "Left sum", L);
    VAL(o, "Right sum", R);
    VAL(o, "Trapezoid", T);
    if (x[n - 1] != x[0]) VAL(o, "Average value " G_APX, T / (x[n - 1] - x[0]));
    MSG(o, "Widths can be unequal");
}

/* ================= Using integrals ================= */
static void f_area(const In *in, Out *o)
{
    int f, g, hdf, n, ap;
    real a, b, A, s;
    static real r[MAXR];   /* static: keeps the small CE stack free */
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0 || (g = getf(in, 1, V_X, o)) < 0) return;
    hdf = sym_mk(N_SUB, f, g);
    if (in->blank[2] || in->blank[3]) {
        n = roots(hdf, -10, 10, r, MAXR);
        if (n < 0) { MSG(o, "The curves are the same"); return; }
        LISTX(o, "Meet at x =", r, n);
        if (n < 2) { MSG(o, "Need 2 crossings, or fill in a and b"); return; }
        a = in->blank[2] ? r[0] : in->v[2];
        b = in->blank[3] ? r[n - 1] : in->v[3];
    } else { a = in->v[2]; b = in->v[3]; }
    if (b <= a) { MSG(o, "b must be larger than a"); return; }
    A = abs_integral(hdf, a, b, &ap);
    VALT(o, ap ? "Area " G_APX : "Area", A, 1e-8L);
    s = integral(hdf, a, b, 0);
    if (fabsl(fabsl(s) - A) <= 1e-9L * (1 + A)) MSG(o, s >= 0 ? "Top: f, bottom: g" : "Top: g, bottom: f");
    else MSG(o, "They cross: area adds each piece");
}
static void f_washer(const In *in, Out *o)
{
    int R, r, k, ig, ap;
    real a = in->v[2], b = in->v[3], V;
    begin();
    if ((R = getf(in, 0, V_X, o)) < 0) return;
    r = in->blank[1] ? sym_num(0) : getf(in, 1, V_X, o);
    if (r < 0) return;
    if (in->blank[2] || in->blank[3]) { MSG(o, "Fill in a and b"); return; }
    k = sym_num(in->blank[4] ? 0 : in->v[4]);
    ig = sym_mk(N_MUL, sym_mk(N_PI, 0, 0), sym_mk(N_SUB, sym_mk(N_POW, sym_mk(N_SUB, R, k), sym_num(2)),
                                                    sym_mk(N_POW, sym_mk(N_SUB, r, k), sym_num(2))));
    ig = sym_simp(ig);
    EXPR(o, "Integrand", ig);
    V = integral(ig, a, b, &ap);
    if (V < 0) { V = -V; MSG(o, "(outer and inner were swapped)"); }
    VALT(o, ap ? "Volume " G_APX : "Volume", V, 1e-9L);
    MSG(o, "V = " G_PI " " G_DOT " integral of (R" G_SQ " - r" G_SQ ")");
}
static void f_cross(const In *in, Out *o)
{
    static const real fac[4] = {1, PIL / 8, 0.4330127018922193L, 0.5L};
    static const char *const nm[4] = {"squares", "semicircles", "equilateral triangles", "isosceles right triangles"};
    int f, g, s, ig, ap, sh = (int)(in->v[4] + 0.5L);
    real V;
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    g = in->blank[1] ? sym_num(0) : getf(in, 1, V_X, o);
    if (g < 0) return;
    if (in->blank[2] || in->blank[3]) { MSG(o, "Fill in a and b"); return; }
    if (sh < 1 || sh > 4) { MSG(o, "Shape: 1 square, 2 semicircle,"); MSG(o, "3 equilateral, 4 isos. right tri."); return; }
    s = sym_mk(N_SUB, f, g);
    ig = sym_mk(N_POW, s, sym_num(2));
    V = fac[sh - 1] * integral(ig, in->v[2], in->v[3], &ap);
    LS(o, "Cross sections", nm[sh - 1]);
    VALT(o, ap ? "Volume " G_APX : "Volume", V, 1e-9L);
    MSG(o, sh == 1 ? "A = s" G_SQ : sh == 2 ? "A = " G_PI "s" G_SQ "/8  (s = diameter)" : sh == 3 ? "A = (" G_SQRT "3/4)s" G_SQ : "A = s" G_SQ "/2  (s = leg)");
}
static void f_avg(const In *in, Out *o)
{
    int f, n, ap;
    real a = in->v[1], b = in->v[2], I, av;
    static real r[MAXR];   /* static: keeps the small CE stack free */
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 3, o)) return;
    if (b <= a) { MSG(o, "b must be larger than a"); return; }
    I = integral(f, a, b, &ap);
    av = I / (b - a);
    VAL(o, "Integral", I);
    VAL(o, "Average value", av);
    n = roots(sym_mk(N_SUB, f, sym_num(av)), a, b, r, MAXR);
    LISTX(o, "f(c) = avg at c =", r, n < 0 ? 0 : n);
    MSG(o, "avg = (1/(b - a)) " G_DOT " integral");
}
static void f_vmotion(const In *in, Out *o)
{
    int v, acc, n, i, k = 0, ap;
    real a = in->v[1], b = in->v[2], disp, dist;
    static real r[MAXR], turn[MAXR];   /* static: keeps the small CE stack free */
    begin();
    sym_var = 't';
    if ((v = getf(in, 0, V_T, o)) < 0) return;
    if (in->blank[1] || in->blank[2]) { MSG(o, "Fill in the start and end times"); return; }
    if (b <= a) { MSG(o, "End time must be larger"); return; }
    acc = D(v);
    EXPR(o, "a(t) =", acc);
    disp = integral(v, a, b, &ap);
    dist = abs_integral(v, a, b, &ap);
    VAL(o, "Displacement", disp);
    VAL(o, "Total distance", dist);
    VAL(o, "Average velocity", disp / (b - a));
    if (!in->blank[3]) VAL(o, "Position at end", in->v[3] + disp);
    n = roots(v, a, b, r, MAXR);
    for (i = 0; i < n; i++) {
        real del = (b - a) / 2000;
        if (r[i] > a && r[i] < b && (fx(v, r[i] - del) > 0) != (fx(v, r[i] + del) > 0)) turn[k++] = r[i];
    }
    LISTX(o, "Turns at t =", turn, k);
}
static void f_arclen(const In *in, Out *o)
{
    int f, d, ig, ap;
    real L;
    begin();
    if ((f = getf(in, 0, V_X, o)) < 0) return;
    if (!need(in, 3, o)) return;
    d = D(f);
    EXPR(o, "f'(x) =", d);
    ig = sym_fn(F_SQRT, sym_mk(N_ADD, sym_num(1), sym_mk(N_POW, d, sym_num(2))));
    L = integral(ig, in->v[1], in->v[2], &ap);
    VALT(o, ap ? "Arc length " G_APX : "Arc length", L, 1e-9L);
    MSG(o, "L = integral of " G_SQRT "(1 + f'(x)" G_SQ ")");
}

/* ================= Differential equations ================= */
static void f_euler(const In *in, Out *o)
{
    int F, i, n = in->blank[4] ? 5 : (int)(in->v[4] + 0.5L);
    real x = in->v[1], y = in->v[2], h = in->v[3];
    char t[24], u[24];
    begin();
    if ((F = getf(in, 0, V_X | V_Y, o)) < 0) return;
    if (in->blank[1] || in->blank[2] || in->blank[3]) { MSG(o, "Fill in x0, y0 and the step"); return; }
    if (n < 1 || n > 24) { MSG(o, "Steps: 1 to 24"); return; }
    for (i = 1; i <= n; i++) {
        real s = sym_eval(F, x, y);
        if (is_bad(s)) { MSG(o, "dy/dx is undefined: stopped"); return; }
        y += h * s; x += h;
        num_fmt(clean(x), 6, t); num_fmt(clean(y), kit_dig, u);
        nl(o); S(o, "x = "); S(o, t); S(o, "\ty " G_APX " "); S(o, u);
    }
    MSG(o, "y(new) = y + step " G_DOT " dy/dx");
}
static void f_slopes(const In *in, Out *o)
{
    int F, i, j;
    char t[24];
    begin();
    if ((F = getf(in, 0, V_X | V_Y, o)) < 0) return;
    nl(o); S(o, "y \\ x ");
    for (j = 0; j < in->ln[1] && j < 5; j++) { SH(in->list[1][j], t); S(o, "  "); S(o, t); }
    for (i = in->ln[2] - 1; i >= 0 && o->n < OUTL; i--) {
        SH(in->list[2][i], t);
        nl(o); S(o, t); S(o, ":  ");
        while (o->pos < 6) S(o, " ");
        for (j = 0; j < in->ln[1] && j < 5; j++) {
            real s = sym_eval(F, in->list[1][j], in->list[2][i]);
            if (is_bad(s)) S(o, " undef");
            else { num_fmt(clean(s), 3, t); S(o, " "); S(o, t); }
            S(o, " ");
        }
    }
    MSG(o, "0 = flat, + rises, - falls");
}
static void f_expmodel(const In *in, Out *o)
{
    real t1 = in->v[0], y1 = in->v[1], t2 = in->v[2], y2 = in->v[3], k, C;
    char t[24], b[64];
    if (!need(in, 4, o)) return;
    if (t1 == t2 || y1 <= 0 || y2 <= 0) { MSG(o, "Need 2 times and positive amounts"); return; }
    k = logl(y2 / y1) / (t2 - t1);
    C = y1 * expl(-k * t1);
    VAL(o, "k", k);
    VAL(o, "C = y(0)", C);
    b[0] = 0; sapp(b, "y = ", 64); num_fmt(C, 6, t); sapp(b, t, 64); sapp(b, " e^(", 64); num_fmt(k, 6, t); sapp(b, t, 64); sapp(b, "t)", 64);
    nl(o); S(o, b);
    if (k > 0) VAL(o, "Doubling time", logl(2.0L) / k);
    else if (k < 0) VAL(o, "Half-life", -logl(2.0L) / k);
    if (!in->blank[4]) { char lab[32]; atlab(lab, "y(", in->v[4], ")"); VAL(o, lab, C * expl(k * in->v[4])); }
    MSG(o, "From dy/dt = k" G_DOT "y");
}

/* ================= calculator and graph ================= */
static void f_kcalc(const In *in, Out *o)
{
    VAL(o, "=", in->v[0]);
    if (!is_bad(in->v[0]) && !is_int(in->v[0])) {
        int32_t p, q;
        if (num_frac(clean(in->v[0]), &p, &q) && (p > q || -p > q)) {
            int32_t r = p % q;
            nl(o); S(o, "Mixed\t"); I(o, p / q); S(o, " and "); I(o, r < 0 ? -r : r); S(o, "/"); I(o, q);
        }
    }
    MSG(o, "Angles are in radians");
}
static void f_graphmsg(const In *in, Out *o)
{
    (void)in;
    MSG(o, "Press enter to draw the graph");
}

#define N2 {T_NUM, T_NUM}
#define N3 {T_NUM, T_NUM, T_NUM}
#define N4 {T_NUM, T_NUM, T_NUM, T_NUM}
#define N5 {T_NUM, T_NUM, T_NUM, T_NUM, T_NUM}
#define OE F_ONENTER
#define OB (F_ONENTER | F_BLANKOK)
static const Calc derivs[] = {
    {"Derivative", "f'(x), simplified", "Optional: a value of x to plug in", 2, OB,
     {"f(x) =", "at x ="}, {0}, {T_EXPR, T_NUM}, f_deriv},
    {"Higher derivatives", "f'(x), f''(x), f'''(x)", "Optional: a value of x to plug in", 2, OB,
     {"f(x) =", "at x ="}, {0}, {T_EXPR, T_NUM}, f_higher},
    {"Tangent and normal line", "y - f(a) = f'(a)(x - a)", "Normal line slope = -1 / f'(a)", 2, OE,
     {"f(x) =", "a  (x value)"}, {0}, {T_EXPR, T_NUM}, f_tangent},
    {"Implicit differentiation", "dy/dx = -(d/dx) / (d/dy)", "[alpha][1] types y.  Point is optional", 4, OB,
     {"Left side", "Right side", "Point x", "Point y"}, {0, 0, 0, 0}, {T_EXPRY, T_EXPRY, T_NUM, T_NUM}, f_implicit},
    {"Derivative of an inverse", "(f^-1)'(b) = 1 / f'(a), f(a) = b", "Finds a for you", 2, OE,
     {"f(x) =", "b  (output of f)"}, {0}, {T_EXPR, T_NUM}, f_inverse},
    {"Estimate f'(c) from a table", "Slope between nearby table points", "Type x values, then f(x) values", 3, OE,
     {"x values", "f(x) list", "c"}, {0}, {T_LIST, T_LIST, T_CALC}, f_dtable},
};
static const Calc usederivs[] = {
    {"Increasing, decreasing, extrema", "Sign of f' and critical points", "Interval optional (default -10 to 10)", 3, OB,
     {"f(x) =", "From a", "To b"}, {0}, {T_EXPR, T_CALC, T_CALC}, f_incdec},
    {"Concavity and inflection", "Sign of f''", "Interval optional (default -10 to 10)", 3, OB,
     {"f(x) =", "From a", "To b"}, {0}, {T_EXPR, T_CALC, T_CALC}, f_concave},
    {"Mean Value Theorem", "f'(c) = (f(b) - f(a)) / (b - a)", "Finds every c in (a, b)", 3, OE,
     {"f(x) =", "a", "b"}, {0}, {T_EXPR, T_CALC, T_CALC}, f_mvt},
    {"Linear approximation", "L(x) = f(a) + f'(a)(x - a)", "Also says over or under estimate", 3, OE,
     {"f(x) =", "a (known)", "x to est."}, {0}, {T_EXPR, T_CALC, T_CALC}, f_linapprox},
    {"Newton's method", "x(n+1) = x(n) - f(x(n)) / f'(x(n))", "Steps optional (default 5)", 3, OB,
     {"f(x) =", "Start x0", "Steps"}, {0}, {T_EXPR, T_CALC, T_CALC}, f_newton},
    {"Motion from position", "v = s'(t),  a = v'(t)", "[X,T," G_THETA ",n] types t.  Both optional", 3, OB,
     {"s(t) =", "at t =", "0 to t ="}, {0}, {T_EXPRT, T_CALC, T_CALC}, f_motion},
};
static const Calc limits[] = {
    {"Limit as x " G_ARROW " a", "Left, right, and continuity", "Uses values very close to a", 2, OE,
     {"f(x) =", "a ="}, {0}, {T_EXPR, T_CALC}, f_limit},
    {"Limit at infinity", "x " G_ARROW " " G_INF " and x " G_ARROW " -" G_INF, "Gives horizontal asymptotes", 1, OE,
     {"f(x) ="}, {0}, {T_EXPR}, f_liminf},
    {"L'Hopital's rule", "lim f/g = lim f'/g'", "Leave a empty for x " G_ARROW " " G_INF, 3, OB,
     {"f(x) =", "g(x) =", "a ="}, {0}, {T_EXPR, T_EXPR, T_CALC}, f_lhop},
    {"Intermediate Value Thm", "f(c) = k for some c in [a, b]", "Finds every c", 4, OE,
     {"f(x) =", "a", "b", "k"}, {0}, {T_EXPR, T_CALC, T_CALC, T_CALC}, f_ivt},
};
static const Calc integs[] = {
    {"Antiderivative", "F(x) + C, checked by differentiating", "u-sub and by parts are tried", 1, OE,
     {"f(x) ="}, {0}, {T_EXPR}, f_antider},
    {"Definite integral", "F(b) - F(a)", "Also gives total area (|f|)", 3, OE,
     {"f(x) =", "a  (lower)", "b  (upper)"}, {0}, {T_EXPR, T_CALC, T_CALC}, f_definite},
    {"Riemann sums", "Left, right, midpoint, trapezoid", "n = number of rectangles", 4, OE,
     {"f(x) =", "a", "b", "n"}, {0, 0, 0, "4"}, {T_EXPR, T_CALC, T_CALC, T_CALC}, f_riemann},
    {"Derivative of an integral", "d/dx of integral from h(x) to g(x)", "f in t: [X,T," G_THETA ",n].  h optional", 3, OB,
     {"f(t) =", "Upper g(x)", "Lower h(x)"}, {0}, {T_EXPRT, T_EXPR, T_EXPR}, f_ftc},
    {"Riemann sums from a table", "Left, right, trapezoid", "Type x values, then f(x) values", 2, OE,
     {"x values", "f(x) list"}, {0}, {T_LIST, T_LIST}, f_itable},
};
static const Calc useintegs[] = {
    {"Area between curves", "integral of |f - g|", "a and b optional: uses crossings", 4, OB,
     {"f(x) =", "g(x) =", "a", "b"}, {0, "0", 0, 0}, {T_EXPR, T_EXPR, T_CALC, T_CALC}, f_area},
    {"Volume: disk or washer", "Around the line y = k", "Inner r(x) = 0 gives a disk", 5, OB,
     {"Outer R(x)", "Inner r(x)", "a", "b", "Axis y ="}, {0, "0", 0, 0, "0"}, {T_EXPR, T_EXPR, T_CALC, T_CALC, T_CALC}, f_washer},
    {"Volume: cross sections", "Side s = f(x) - g(x)", "Shape 1 sq, 2 semicirc, 3 equil, 4 rt", 5, OB,
     {"Top f(x)", "Bot. g(x)", "a", "b", "Shape 1-4"}, {0, "0", 0, 0, "1"}, {T_EXPR, T_EXPR, T_CALC, T_CALC, T_CALC}, f_cross},
    {"Average value", "(1 / (b - a)) " G_DOT " integral", "Also finds c with f(c) = average", 3, OE,
     {"f(x) =", "a", "b"}, {0}, {T_EXPR, T_CALC, T_CALC}, f_avg},
    {"Motion from velocity", "Displacement and total distance", "[X,T," G_THETA ",n] types t", 4, OB,
     {"v(t) =", "Start t", "End t", "Start pos."}, {0}, {T_EXPRT, T_CALC, T_CALC, T_CALC}, f_vmotion},
    {"Arc length", "integral of " G_SQRT "(1 + f'(x)" G_SQ ")", 0, 3, OE,
     {"f(x) =", "a", "b"}, {0}, {T_EXPR, T_CALC, T_CALC}, f_arclen},
};
static const Calc diffeq[] = {
    {"Euler's method", "y(new) = y + step " G_DOT " dy/dx", "[alpha][1] types y", 5, OB,
     {"dy/dx =", "x0", "y0", "Step", "Steps"}, {0, 0, 0, 0, "5"}, {T_EXPRY, T_CALC, T_CALC, T_CALC, T_CALC}, f_euler},
    {"Slope field values", "dy/dx at each point of a grid", "[alpha][1] types y", 3, OE,
     {"dy/dx =", "x values", "y values"}, {0, "-1,0,1", "-1,0,1"}, {T_EXPRY, T_LIST, T_LIST}, f_slopes},
    {"Exponential model", "y = C" G_DOT "e^(kt), from dy/dt = ky", "Last box optional: predict y", 5, OB,
     {"Time t1", "Amount y1", "Time t2", "Amount y2", "Predict at t"}, {0}, N5, f_expmodel},
};
static const Calc toolbox[] = {
    {"Solve an equation", "left side = right side", "[X,T," G_THETA ",n] types x.  Radians.", 2, OE,
     {"Left", "Right"}, {0, "0"}, {T_EXPR, T_EXPR}, f_solve},
    {"Table of values", "Six rows starting at x", "[X,T," G_THETA ",n] types x", 3, 0,
     {"f(x) =", "Start x", "Step"}, {0, "0", "1"}, {T_EXPR, T_CALC, T_CALC}, f_table},
    {"Factor a polynomial", "Coefficients, highest power first", "x" G_SQ "-5x+6 is typed 1,-5,6", 1, 0,
     {"Coeffs"}, {0}, {T_LIST}, f_factor},
    {"Quadratic solver", "ax" G_SQ " + bx + c = 0", 0, 3, 0,
     {"a", "b", "c"}, {0}, N3, f_quad},
};
