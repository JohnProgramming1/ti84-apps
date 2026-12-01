/* KIRK symbolic engine: parse, evaluate, differentiate, simplify, print, integrate.
   All nodes live in one pool that is reset before each calculation. */
#include "sym.h"
#include <math.h>
#include <string.h>

#define PI_L 3.14159265358979323846L
#define E_L  2.71828182845904523536L

#ifndef NPOOL
#define NPOOL 1500
#endif
static Node sn[NPOOL];
static int sused = 1;
int serr;
/* The CE stack is only about 4 KB, so very deep expressions stop with an error instead of crashing */
#ifdef KIT_HOST
int host_lowstack;
#define LOWSTACK() host_lowstack
#else
static int LOWSTACK(void) { volatile char probe; return (unsigned long)&probe < 0xD1987EUL + 1100; }
#endif
char sym_var = 'x';

#define OP(n) (sn[n].op)
#define FN_(n) (sn[n].fn)
#define A(n) (sn[n].a)
#define B(n) (sn[n].b)
#define V(n) (sn[n].v)

void sym_reset(void)
{
    sused = 1; serr = 0;
    sn[0].op = N_NUM; sn[0].fn = 0; sn[0].a = sn[0].b = 0; sn[0].v = 0;
}
int sym_mark(void) { return sused; }
void sym_release(int m) { if (m >= 1 && m <= sused) sused = m; }

static int node(int op, int fn, int a, int b, real v)
{
    Node *d;
    if (sused >= NPOOL) { serr = 1; return 0; }
    d = &sn[sused];
    d->op = (uint8_t)op; d->fn = (uint8_t)fn; d->a = (int16_t)a; d->b = (int16_t)b; d->v = v;
    return sused++;
}
int sym_num(real v) { return node(N_NUM, 0, 0, 0, v); }
int sym_mk(int op, int a, int b) { return node(op, 0, a, b, 0); }
int sym_fn(int f, int a) { return node(N_FN, f, a, 0, 0); }
static int X_(void) { return node(N_X, 0, 0, 0, 0); }

#define NUM(v) sym_num(v)
#define ADD(a, b) sym_mk(N_ADD, a, b)
#define SUB(a, b) sym_mk(N_SUB, a, b)
#define MUL(a, b) sym_mk(N_MUL, a, b)
#define DIV(a, b) sym_mk(N_DIV, a, b)
#define POW(a, b) sym_mk(N_POW, a, b)
#define NEG(a) sym_mk(N_NEG, a, 0)
#define FNC(f, a) sym_fn(f, a)

static int isnum(int n, real v) { return OP(n) == N_NUM && V(n) == v; }
static int near(real a, real b)
{
    real s = fabsl(a) > fabsl(b) ? fabsl(a) : fabsl(b);
    return fabsl(a - b) <= 1e-12L * (s > 1 ? s : 1);
}

int sym_has(int n, int var)
{
    switch (OP(n)) {
    case N_X: case N_Y: return OP(n) == var;
    case N_NUM: case N_PI: case N_E: return 0;
    case N_NEG: case N_FN: return sym_has(A(n), var);
    default: return sym_has(A(n), var) || sym_has(B(n), var);
    }
}
static int hasv(int n) { return sym_has(n, N_X) || sym_has(n, N_Y); }

/* ================= parsing ================= */
static const char *pp;
static int pvars, pdep, perr;
static const struct { const char *s; uint8_t len, f; } fnames[] = {
    {"arcsin(", 7, F_ASIN}, {"arccos(", 7, F_ACOS}, {"arctan(", 7, F_ATAN},
    {"sin(", 4, F_SIN}, {"cos(", 4, F_COS}, {"tan(", 4, F_TAN},
    {"sec(", 4, F_SEC}, {"csc(", 4, F_CSC}, {"cot(", 4, F_COT},
    {"ln(", 3, F_LN}, {"log(", 4, F_LOG}, {"abs(", 4, F_ABS},
};
#define NFNAME (int)(sizeof fnames / sizeof fnames[0])
static const char *const fprint[] = {"sin", "cos", "tan", "sec", "csc", "cot", "ln", "log", G_SQRT,
                                     "arcsin", "arccos", "arctan", "abs"};

static int fn_at(const char *s)
{
    int i;
    for (i = 0; i < NFNAME; i++)
        if (!strncmp(s, fnames[i].s, fnames[i].len)) return i;
    return -1;
}
static int var_at(char c)
{
    return (c == 'x' && (pvars & V_X)) || (c == 'y' && (pvars & V_Y)) || (c == 't' && (pvars & V_T));
}
static int starts_primary(void)
{
    char c = *pp;
    return (c >= '0' && c <= '9') || c == '.' || c == '(' || c == C_SQRT || c == C_PI || c == 'e' ||
           fn_at(pp) >= 0 || var_at(c);
}

static int p_expr(void);
static int p_unary(void);

static int p_primary(void)
{
    char c = *pp;
    int r = 0, i;
    if (++pdep > 20) { perr = 1; return 0; }
    if ((c >= '0' && c <= '9') || c == '.') {
        real v = 0, sc = 1;
        int dg = 0;
        while (*pp >= '0' && *pp <= '9') { v = v * 10 + (*pp - '0'); pp++; dg++; }
        if (*pp == '.') {
            pp++;
            while (*pp >= '0' && *pp <= '9') { sc /= 10; v += (*pp - '0') * sc; pp++; dg++; }
        }
        if (!dg) perr = 1;
        r = NUM(v);
    } else if (c == '(') {
        pp++;
        r = p_expr();
        if (*pp == ')') pp++;
        else if (*pp) perr = 1;          /* a missing ")" at the very end is fine */
    } else if ((i = fn_at(pp)) >= 0) {
        pp += fnames[i].len;
        r = p_expr();
        if (*pp == ')') pp++;
        else if (*pp) perr = 1;
        r = FNC(fnames[i].f, r);
    } else if (c == C_SQRT) {
        pp++;
        r = FNC(F_SQRT, p_primary());
    } else if (fn_at(pp) < 0 && var_at(c)) {
        pp++;
        r = node(c == 'y' ? N_Y : N_X, 0, 0, 0, 0);
    } else if (c == 'e') {
        pp++;
        r = node(N_E, 0, 0, 0, 0);
    } else if (c == C_PI) {
        pp++;
        r = node(N_PI, 0, 0, 0, 0);
    } else perr = 1;
    pdep--;
    return r;
}
static int p_power(void)
{
    int b = p_primary(), e;
    if (*pp == '^' && !perr) {
        pp++;
        if (++pdep > 20) { perr = 1; return 0; }
        e = p_unary();
        pdep--;
        return POW(b, e);
    }
    return b;
}
static int p_unary(void)
{
    int v;
    if (*pp == '-') {
        pp++;
        if (++pdep > 20) { perr = 1; return 0; }
        v = p_unary();
        pdep--;
        return NEG(v);
    }
    return p_power();
}
static int p_term(void)
{
    int v = p_unary();
    while (!perr && !serr) {
        if (*pp == '*') { pp++; v = MUL(v, p_unary()); }
        else if (*pp == '/') { pp++; v = DIV(v, p_unary()); }
        else if (starts_primary()) v = MUL(v, p_power());
        else break;
    }
    return v;
}
static int p_expr(void)
{
    int v = p_term();
    while (!perr && !serr) {
        if (*pp == '+') { pp++; v = ADD(v, p_term()); }
        else if (*pp == '-') { pp++; v = SUB(v, p_term()); }
        else break;
    }
    return v;
}
int sym_parse(const char *s, int vars)
{
    int r;
    pp = s; pvars = vars; pdep = 0; perr = 0;
    if (!*s) return -1;
    r = p_expr();
    if (*pp || perr || serr) return -1;
    return r;
}

/* ================= evaluation ================= */
static real nanv(void) { volatile real z = 0; return z / z; }
static real fneval(int f, real u)
{
    real c;
    if (u != u) return u;
    switch (f) {
    case F_SIN: return sinl(u);
    case F_COS: return cosl(u);
    case F_TAN: c = cosl(u); return fabsl(c) < 1e-15L ? nanv() : sinl(u) / c;
    case F_SEC: c = cosl(u); return fabsl(c) < 1e-15L ? nanv() : 1 / c;
    case F_CSC: c = sinl(u); return fabsl(c) < 1e-15L ? nanv() : 1 / c;
    case F_COT: c = sinl(u); return fabsl(c) < 1e-15L ? nanv() : cosl(u) / c;
    case F_LN: return u > 0 ? logl(u) : nanv();
    case F_LOG: return u > 0 ? log10l(u) : nanv();
    case F_SQRT: return u >= 0 ? sqrtl(u) : (u > -1e-14L ? 0 : nanv());
    case F_ASIN: return fabsl(u) <= 1 ? asinl(u) : nanv();
    case F_ACOS: return fabsl(u) <= 1 ? acosl(u) : nanv();
    case F_ATAN: return atanl(u);
    case F_ABS: return fabsl(u);
    }
    return nanv();
}
real sym_eval(int n, real x, real y)
{
    real a, b;
    if (LOWSTACK()) return NAN;
    switch (OP(n)) {
    case N_NUM: return V(n);
    case N_X: return x;
    case N_Y: return y;
    case N_PI: return PI_L;
    case N_E: return E_L;
    case N_NEG: return -sym_eval(A(n), x, y);
    case N_FN: return fneval(FN_(n), sym_eval(A(n), x, y));
    }
    a = sym_eval(A(n), x, y);
    b = sym_eval(B(n), x, y);
    switch (OP(n)) {
    case N_ADD: return a + b;
    case N_SUB: return a - b;
    case N_MUL: return a * b;
    case N_DIV: return b == 0 ? nanv() : a / b;
    case N_POW: return kit_pow(a, b);
    }
    return nanv();
}

/* ================= differentiation ================= */
int sym_diff(int n, int var)
{
    int a = A(n), b = B(n), du;
    if (!serr && LOWSTACK()) serr = 1;
    if (serr) return 0;
    if (!sym_has(n, var)) return NUM(0);
    switch (OP(n)) {
    case N_X: case N_Y: return NUM(1);
    case N_NEG: return NEG(sym_diff(a, var));
    case N_ADD: return ADD(sym_diff(a, var), sym_diff(b, var));
    case N_SUB: return SUB(sym_diff(a, var), sym_diff(b, var));
    case N_MUL:
        if (!sym_has(a, var)) return MUL(a, sym_diff(b, var));
        if (!sym_has(b, var)) return MUL(sym_diff(a, var), b);
        return ADD(MUL(sym_diff(a, var), b), MUL(a, sym_diff(b, var)));
    case N_DIV:
        if (!sym_has(b, var)) return DIV(sym_diff(a, var), b);
        return DIV(SUB(MUL(sym_diff(a, var), b), MUL(a, sym_diff(b, var))), POW(b, NUM(2)));
    case N_POW:
        if (!sym_has(b, var)) return MUL(MUL(b, POW(a, SUB(b, NUM(1)))), sym_diff(a, var));
        if (!sym_has(a, var)) return MUL(MUL(n, FNC(F_LN, a)), sym_diff(b, var));
        return MUL(n, ADD(MUL(sym_diff(b, var), FNC(F_LN, a)), DIV(MUL(b, sym_diff(a, var)), a)));
    case N_FN:
        du = sym_diff(a, var);
        switch (FN_(n)) {
        case F_SIN: return MUL(FNC(F_COS, a), du);
        case F_COS: return MUL(NEG(FNC(F_SIN, a)), du);
        case F_TAN: return MUL(POW(FNC(F_SEC, a), NUM(2)), du);
        case F_SEC: return MUL(MUL(FNC(F_SEC, a), FNC(F_TAN, a)), du);
        case F_CSC: return MUL(NEG(MUL(FNC(F_CSC, a), FNC(F_COT, a))), du);
        case F_COT: return MUL(NEG(POW(FNC(F_CSC, a), NUM(2))), du);
        case F_LN: return DIV(du, a);
        case F_LOG: return DIV(du, MUL(a, FNC(F_LN, NUM(10))));
        case F_SQRT: return DIV(du, MUL(NUM(2), FNC(F_SQRT, a)));
        case F_ASIN: return DIV(du, FNC(F_SQRT, SUB(NUM(1), POW(a, NUM(2)))));
        case F_ACOS: return NEG(DIV(du, FNC(F_SQRT, SUB(NUM(1), POW(a, NUM(2))))));
        case F_ATAN: return DIV(du, ADD(NUM(1), POW(a, NUM(2))));
        case F_ABS: return MUL(DIV(a, FNC(F_ABS, a)), du);
        }
    }
    return NUM(0);
}

int sym_subst(int n, int r)
{
    switch (OP(n)) {
    case N_X: return r;
    case N_NUM: case N_Y: case N_PI: case N_E: return n;
    case N_NEG: return NEG(sym_subst(A(n), r));
    case N_FN: return FNC(FN_(n), sym_subst(A(n), r));
    default: return sym_mk(OP(n), sym_subst(A(n), r), sym_subst(B(n), r));
    }
}

/* ================= comparing ================= */
static int eqn(int a, int b)
{
    if (a == b) return 1;
    if (OP(a) != OP(b)) return 0;
    switch (OP(a)) {
    case N_NUM: return near(V(a), V(b));
    case N_X: case N_Y: case N_PI: case N_E: return 1;
    case N_NEG: return eqn(A(a), A(b));
    case N_FN: return FN_(a) == FN_(b) && eqn(A(a), A(b));
    default: return eqn(A(a), A(b)) && eqn(B(a), B(b));
    }
}
static int rank(int n)
{
    switch (OP(n)) {
    case N_NUM: return 0;
    case N_PI: case N_E: return 1;
    case N_X: return 2;
    case N_Y: return 3;
    case N_FN: return 5;
    case N_POW: return 6;
    case N_ADD: case N_SUB: return 7;
    default: return 8;
    }
}
static int cmpn(int a, int b)
{
    int ra = rank(a), rb = rank(b), c;
    if (ra != rb) return ra < rb ? -1 : 1;
    switch (OP(a)) {
    case N_NUM: return near(V(a), V(b)) ? 0 : V(a) < V(b) ? -1 : 1;
    case N_X: case N_Y: case N_PI: case N_E: return OP(a) == OP(b) ? 0 : OP(a) < OP(b) ? -1 : 1;
    case N_FN: {
        static const uint8_t ford[] = {0, 1, 4, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12};
        if (FN_(a) != FN_(b)) return ford[FN_(a)] < ford[FN_(b)] ? -1 : 1;
        return cmpn(A(a), A(b));
    }
    }
    if (OP(a) != OP(b)) return OP(a) < OP(b) ? -1 : 1;
    if (OP(a) == N_NEG) return cmpn(A(a), A(b));
    c = cmpn(A(a), A(b));
    return c ? c : cmpn(B(a), B(b));
}

/* ================= polynomials ================= */
#define PDEG 12
#define NPST 48
static real pst[NPST][PDEG + 1];
static int psp;
static real *palloc(void) { if (psp >= NPST) { serr = 1; return 0; } return pst[psp++]; }

static int pdeg(real *c, int d)
{
    real mx = 0;
    int i;
    for (i = 0; i <= d; i++) if (fabsl(c[i]) > mx) mx = fabsl(c[i]);
    while (d > 0 && fabsl(c[d]) <= 1e-12L * mx) { c[d] = 0; d--; }
    return d;
}
static int pconv(int n, real *o)
{
    real *t, *u;
    int i, j, da, db, r = -1, ps = psp, k;
    for (i = 0; i <= PDEG; i++) o[i] = 0;
    switch (OP(n)) {
    case N_NUM: o[0] = V(n); return 0;
    case N_X: o[1] = 1; return 1;
    case N_NEG:
        da = pconv(A(n), o);
        for (i = 0; i <= PDEG; i++) o[i] = -o[i];
        return da;
    case N_ADD: case N_SUB:
        if (!(t = palloc())) break;
        da = pconv(A(n), o);
        db = da < 0 ? -1 : pconv(B(n), t);
        if (db >= 0) {
            for (i = 0; i <= PDEG; i++) o[i] += OP(n) == N_ADD ? t[i] : -t[i];
            r = pdeg(o, da > db ? da : db);
        }
        break;
    case N_MUL:
        if (!(t = palloc()) || !(u = palloc())) break;
        da = pconv(A(n), t);
        db = da < 0 ? -1 : pconv(B(n), u);
        if (db >= 0 && da + db <= PDEG) {
            for (i = 0; i <= da; i++)
                for (j = 0; j <= db; j++) o[i + j] += t[i] * u[j];
            r = pdeg(o, da + db);
        }
        break;
    case N_DIV:
        if (!(t = palloc())) break;
        da = pconv(A(n), o);
        db = da < 0 ? -1 : pconv(B(n), t);
        if (db == 0 && t[0] != 0) {
            for (i = 0; i <= da; i++) o[i] /= t[0];
            r = da;
        }
        break;
    case N_POW:
        if (OP(B(n)) != N_NUM || !is_int(V(B(n))) || V(B(n)) < 0 || V(B(n)) > PDEG) break;
        k = (int)(V(B(n)) + 0.5L);
        if (!(t = palloc()) || !(u = palloc())) break;
        da = pconv(A(n), t);
        if (da < 0 || da * k > PDEG) break;
        o[0] = 1;
        r = 0;
        for (j = 0; j < k; j++) {
            for (i = 0; i <= PDEG; i++) u[i] = 0;
            for (i = 0; i <= r; i++) {
                int m;
                for (m = 0; m <= da; m++) u[i + m] += o[i] * t[m];
            }
            r += da;
            for (i = 0; i <= PDEG; i++) o[i] = u[i];
        }
        r = pdeg(o, r);
        break;
    }
    psp = ps;
    return r;
}
int sym_poly(int n, real *c) { psp = 0; return pconv(n, c); }

/* ================= simplifying ================= */
#define NSCR 320
static int16_t fb[NSCR];         /* product factors: base, exponent */
static real fe[NSCR];
static int fsp;
#define NTS 200
static int16_t tn[NTS];          /* sum terms: rest, coefficient */
static real tc[NTS];
static int tsp;

static int simp(int n);
static int sum_content(int s, real *g);
static int poly_build(const real *c, int d);

static void padd(int b, real e, int b0)
{
    int j;
    for (j = b0; j < fsp; j++)
        if (eqn(fb[j], b)) { fe[j] += e; return; }
    if (fsp >= NSCR) { serr = 1; return; }
    fb[fsp] = (int16_t)b; fe[fsp] = e; fsp++;
}

/* collect the factors of an already simplified node, raised to the power s */
static void pcol_s(int t, real s, int b0, real *k)
{
    int si = is_int(s);
    switch (OP(t)) {
    case N_MUL:
        if (si) { pcol_s(A(t), s, b0, k); pcol_s(B(t), s, b0, k); return; }
        break;
    case N_DIV:
        if (si) { pcol_s(A(t), s, b0, k); pcol_s(B(t), -s, b0, k); return; }
        break;
    case N_NEG:
        if (si) { if (((long)fabsl(s)) % 2) *k = -*k; pcol_s(A(t), s, b0, k); return; }
        break;
    case N_NUM: {
        real r = kit_pow(V(t), s);
        int32_t p, q;
        if (!is_bad(r) && (si || num_frac2(r, 1000, 1e-12L, &p, &q))) { *k *= r; return; }
        break;
    }
    case N_POW:
        if (OP(B(t)) == N_NUM) { pcol_s(A(t), s * V(B(t)), b0, k); return; }
        break;
    case N_FN:
        if (FN_(t) == F_SQRT) { pcol_s(A(t), s / 2, b0, k); return; }
        break;
    case N_ADD: case N_SUB:
        if (si) {
            real g;
            int u = sum_content(t, &g);
            if (g != 1) { *k *= kit_pow(g, s); t = u; }
        }
        break;
    }
    padd(t, s, b0);
}
/* same, for a node that has not been simplified yet */
static void pcol(int n, real s, int b0, real *k)
{
    switch (OP(n)) {
    case N_MUL: pcol(A(n), s, b0, k); pcol(B(n), s, b0, k); return;
    case N_DIV: pcol(A(n), s, b0, k); pcol(B(n), -s, b0, k); return;
    case N_NEG: *k = -*k; pcol(A(n), s, b0, k); return;
    }
    pcol_s(simp(n), s, b0, k);
}

static int mkpow(int b, real e)
{
    if (e == 1) return b;
    if (e == 0.5L) return FNC(F_SQRT, b);
    return POW(b, NUM(e));
}
/* rebuild k * (factors in fb[b0..fsp)) as coefficient, numerator / denominator */
static int pbuild(int b0, real k)
{
    int i, j, num = -1, den = -1, neg, r;
    int32_t p, q;
    real kn, kd = 1;
    for (i = b0, j = b0; i < fsp; i++)
        if (!near(fe[i], 0)) { fb[j] = fb[i]; fe[j] = fe[i]; j++; }
    fsp = j;
    for (i = b0 + 1; i < fsp; i++) {               /* insertion sort: a fixed factor order */
        int16_t b = fb[i];
        real e = fe[i];
        for (j = i; j > b0 && cmpn(fb[j - 1], b) > 0; j--) { fb[j] = fb[j - 1]; fe[j] = fe[j - 1]; }
        fb[j] = b; fe[j] = e;
    }
    if (k == 0) return NUM(0);
    if (is_bad(k) || fsp == b0) return NUM(k);
    neg = k < 0;
    if (neg) k = -k;
    kn = k;
    if (num_frac2(k, 100000, 1e-12L, &p, &q) && q > 1) { kn = p; kd = q; }
    if (kn != 1) num = NUM(kn);
    for (i = b0; i < fsp; i++)
        if (fe[i] > 0) { int f = mkpow(fb[i], fe[i]); num = num < 0 ? f : MUL(num, f); }
    if (kd != 1) den = NUM(kd);
    for (i = b0; i < fsp; i++)
        if (fe[i] < 0) { int f = mkpow(fb[i], -fe[i]); den = den < 0 ? f : MUL(den, f); }
    if (num < 0) num = NUM(1);
    r = den < 0 ? num : DIV(num, den);
    return neg ? NEG(r) : r;
}
static int to_ipoly(int n, Poly *P)          /* polynomial with whole-number coefficients */
{
    int ps = psp, d, i;
    real *c = palloc();
    if (!c) return 0;
    d = pconv(n, c);
    psp = ps;
    if (d < 0 || d > PMAX) return 0;
    for (i = 0; i <= d; i++) if (!is_int(c[i]) || fabsl(c[i]) > 1e9L) return 0;
    memset(P, 0, sizeof *P);
    P->deg = d;
    for (i = 0; i <= d; i++) P->c[i] = (int64_t)(c[i] < 0 ? c[i] - 0.5L : c[i] + 0.5L);
    poly_norm(P);
    return 1;
}
static int poly_node(const Poly *P)           /* factored when it factors */
{
    Fact f;
    int r, i, ps = psp;
    real *c;
    poly_factor(P, &f);
    r = NUM((real)f.content);
    for (i = 0; i < f.nlin; i++) {
        int l = SUB(MUL(NUM(f.q[i]), X_()), NUM(f.p[i]));
        if (f.mult[i] > 1) l = POW(l, NUM(f.mult[i]));
        r = MUL(r, l);
    }
    for (i = 0; i < f.nrest; i++) {
        int k;
        if (!(c = palloc())) break;
        for (k = 0; k <= PDEG; k++) c[k] = k <= f.rest[i].deg ? (real)f.rest[i].c[k] : 0;
        r = MUL(r, poly_build(c, f.rest[i].deg));
        psp = ps;
    }
    return r;
}
static int try_cancel(int r)
{
    int neg = OP(r) == N_NEG, t = neg ? A(r) : r;
    static Poly Pn, Pd, g, q;   /* done with before the simp() call below */
    if (OP(t) != N_DIV || !to_ipoly(A(t), &Pn) || !to_ipoly(B(t), &Pd) || Pd.deg < 1 || Pn.deg < 0) return r;
    poly_gcd(&Pn, &Pd, &g);
    if (g.deg < 1) return r;
    if (!poly_div_exact(&Pn, &g, &q)) return r;
    Pn = q;
    if (!poly_div_exact(&Pd, &g, &q)) return r;
    Pd = q;
    t = DIV(poly_node(&Pn), poly_node(&Pd));
    return simp(neg ? NEG(t) : t);
}
static int simp_prod(int n)
{
    int b0 = fsp, r;
    real k = 1;
    pcol(n, 1, b0, &k);
    r = pbuild(b0, k);
    fsp = b0;
    return try_cancel(r);
}
static int scale(int r, real k)        /* k * r, rebuilt */
{
    int b0 = fsp, out;
    real c = k;
    pcol_s(r, 1, b0, &c);
    out = pbuild(b0, c);
    fsp = b0;
    return out;
}

static void tadd(int r, real k, int t0)
{
    int j;
    for (j = t0; j < tsp; j++)
        if (eqn(tn[j], r)) { tc[j] += k; return; }
    if (tsp >= NTS) { serr = 1; return; }
    tn[tsp] = (int16_t)r; tc[tsp] = k; tsp++;
}
static int split(int t, real *k)        /* t = k * rest */
{
    int b0 = fsp, r;
    real c = 1;
    pcol_s(t, 1, b0, &c);
    r = pbuild(b0, 1);
    fsp = b0;
    *k = c;
    return r;
}
static void scol_s(int t, real s, int t0, real *c)
{
    real k;
    int r;
    switch (OP(t)) {
    case N_ADD: scol_s(A(t), s, t0, c); scol_s(B(t), s, t0, c); return;
    case N_SUB: scol_s(A(t), s, t0, c); scol_s(B(t), -s, t0, c); return;
    case N_NEG: scol_s(A(t), -s, t0, c); return;
    case N_NUM: *c += s * V(t); return;
    }
    r = split(t, &k);
    if (OP(r) == N_NUM) *c += s * k * V(r);
    else tadd(r, s * k, t0);
}
static void scol(int n, real s, int t0, real *c)
{
    switch (OP(n)) {
    case N_ADD: scol(A(n), s, t0, c); scol(B(n), s, t0, c); return;
    case N_SUB: scol(A(n), s, t0, c); scol(B(n), -s, t0, c); return;
    case N_NEG: scol(A(n), -s, t0, c); return;
    }
    scol_s(simp(n), s, t0, c);
}
static int build_sum(int t0, real c)
{
    int i, acc = -1;
    real mx = fabsl(c);
    for (i = t0; i < tsp; i++) if (fabsl(tc[i]) > mx) mx = fabsl(tc[i]);
    if (mx < 1) mx = 1;
    for (i = t0; i < tsp; i++) {
        real k = tc[i];
        int term;
        if (fabsl(k) <= 1e-12L * mx) continue;
        term = scale(tn[i], fabsl(k));
        if (acc < 0) acc = k < 0 ? NEG(term) : term;
        else acc = sym_mk(k < 0 ? N_SUB : N_ADD, acc, term);
    }
    if (fabsl(c) <= 1e-12L * mx) c = 0;
    if (acc < 0) return NUM(c);
    if (c != 0) acc = sym_mk(c < 0 ? N_SUB : N_ADD, acc, NUM(fabsl(c)));
    return acc;
}
static int poly_build(const real *c, int d)
{
    int k, acc = -1, i, cfirst;
    real mx = 0;
    for (k = 0; k <= d; k++) if (fabsl(c[k]) > mx) mx = fabsl(c[k]);
    cfirst = d >= 1 && c[d] < 0 && c[0] > 1e-12L * mx;    /* lead with the positive constant */
    for (i = -1; i <= d; i++) {
        real v;
        int term;
        if (i < 0) { if (!cfirst) continue; k = 0; }
        else { k = d - i; if (cfirst && k == 0) continue; }
        v = c[k];
        if (fabsl(v) <= 1e-12L * mx || v == 0) continue;
        if (k == 0) term = NUM(fabsl(v));
        else { int b0 = fsp; padd(X_(), k, b0); term = pbuild(b0, fabsl(v)); fsp = b0; }
        if (acc < 0) acc = v < 0 ? NEG(term) : term;
        else acc = sym_mk(v < 0 ? N_SUB : N_ADD, acc, term);
    }
    return acc < 0 ? NUM(0) : acc;
}
static int simp_sum(int n)
{
    int t0 = tsp, acc, d, ps = psp;
    real c = 0, *pc;
    scol(n, 1, t0, &c);
    acc = build_sum(t0, c);
    tsp = t0;
    if ((pc = palloc()) != 0) {                   /* polynomials come out expanded, highest power first */
        d = pconv(acc, pc);
        if (d >= 1) acc = poly_build(pc, d);
    }
    psp = ps;
    return acc;
}
/* a sum with whole-number coefficients, divided by their gcd (and made to lead with a + term) */
static int sum_content(int s, real *g)
{
    int t0 = tsp, i, ok = 1, r, lead_neg = 0;
    int64_t gg = 0;
    real c = 0;
    scol_s(s, 1, t0, &c);
    for (i = t0; i < tsp && ok; i++) {
        if (!is_int(tc[i])) ok = 0;
        else gg = gcd64(gg, (int64_t)(tc[i] < 0 ? tc[i] - 0.5L : tc[i] + 0.5L));
    }
    if (ok && c != 0) {
        if (!is_int(c)) ok = 0;
        else gg = gcd64(gg, (int64_t)(c < 0 ? c - 0.5L : c + 0.5L));
    }
    if (tsp > t0) lead_neg = tc[t0] < 0;
    if (!ok || gg < 1) { gg = 1; }
    if (lead_neg) gg = -gg;
    if (gg == 1 || tsp == t0) { tsp = t0; *g = 1; return s; }
    for (i = t0; i < tsp; i++) tc[i] /= (real)gg;
    c /= (real)gg;
    r = build_sum(t0, c);
    tsp = t0;
    *g = (real)gg;
    return r;
}

static int simp(int n)
{
    int a, b, f;
    if (!serr && LOWSTACK()) serr = 1;
    if (serr) return 0;
    switch (OP(n)) {
    case N_NUM: case N_X: case N_Y: case N_PI: case N_E: return n;
    case N_ADD: case N_SUB: return simp_sum(n);
    case N_NEG:
        if (OP(A(n)) == N_ADD || OP(A(n)) == N_SUB) return simp_sum(n);
        return simp_prod(n);
    case N_MUL: case N_DIV: return simp_prod(n);
    case N_POW:
        a = simp(A(n)); b = simp(B(n));
        if (OP(b) == N_NUM) {
            int b0 = fsp, r;
            real k = 1;
            if (V(b) == 0) return NUM(1);
            if (V(b) == 1) return a;
            pcol_s(POW(a, b), 1, b0, &k);
            r = pbuild(b0, k);
            fsp = b0;
            return r;
        }
        if (OP(a) == N_E && OP(b) == N_FN && FN_(b) == F_LN) return A(b);
        if (isnum(a, 1)) return NUM(1);
        return POW(a, b);
    case N_FN:
        a = simp(A(n)); f = FN_(n);
        if (!hasv(a)) {
            real v = fneval(f, sym_eval(a, 0, 0));
            int32_t p, q;
            if (!is_bad(v) && num_frac2(v, 12, 1e-12L, &p, &q)) return NUM((real)p / q);
            if (f == F_SQRT && OP(a) == N_NUM && is_int(V(a)) && V(a) > 1 && V(a) < 1e9L) {
                int32_t o, in;
                simplify_root((int32_t)(V(a) + 0.5L), 2, &o, &in);
                if (o > 1) return MUL(NUM(o), FNC(F_SQRT, NUM(in)));
            }
        }
        if (f == F_LN && OP(a) == N_POW && OP(A(a)) == N_E) return B(a);
        if (f == F_ABS && OP(a) == N_FN && FN_(a) == F_ABS) return a;
        return FNC(f, a);
    }
    return n;
}
static int simp2(int n) { return simp(simp(n)); }
int sym_simp(int n)
{
    fsp = tsp = psp = 0;
    if (serr) return 0;
    return simp2(n);
}

/* ================= printing ================= */
static char *ob;
static int omax, olen;
static void pch(char c) { if (olen < omax - 1) ob[olen++] = c; }
static void pstr(const char *s) { while (*s) pch(*s++); }
static void pnum(real v)
{
    char t[24];
    int32_t p, q;
    if (num_frac2(v, 100000, 1e-12L, &p, &q)) num_nice(v, t);
    else num_fmt(v, 7, t);
    pstr(t);
}
static int prec(int n)
{
    int32_t p, q;
    switch (OP(n)) {
    case N_ADD: case N_SUB: return 1;
    case N_NEG: case N_MUL: case N_DIV: return 2;
    case N_POW: return 3;
    case N_NUM:
        if (V(n) < 0) return 2;
        if (num_frac2(V(n), 100000, 1e-12L, &p, &q) && q > 1) return 2;
        return 5;
    }
    return 5;
}
static void pr(int n, int need);
static int gather(int n, int *f, int m)
{
    if (OP(n) == N_MUL) { m = gather(A(n), f, m); return gather(B(n), f, m); }
    if (m < 16) f[m++] = n;
    return m;
}
static void pmul(int n)
{
    int f[16], m = gather(n, f, 0), i;
    for (i = 0; i < m; i++) {
        int x = f[i], par = prec(x) < 3;
        if (i > 0) {
            int prevnum = OP(f[i - 1]) == N_NUM && prec(f[i - 1]) == 5;
            int prevconst = (OP(f[i - 1]) == N_PI || OP(f[i - 1]) == N_E) && (OP(x) == N_X || OP(x) == N_Y);
            if (OP(x) == N_NUM) pstr(G_DOT);
            else if (!prevnum && !par && !prevconst) pstr(G_DOT);
        }
        if (par) pch('(');
        pr(x, 0);
        if (par) pch(')');
    }
}
static void pr(int n, int need)
{
    int par;
    if (LOWSTACK()) { pch('?'); return; }
    par = prec(n) < need;
    if (par) pch('(');
    switch (OP(n)) {
    case N_NUM: pnum(V(n)); break;
    case N_X: pch(sym_var); break;
    case N_Y: pch('y'); break;
    case N_PI: pstr(G_PI); break;
    case N_E: pch('e'); break;
    case N_ADD:
        pr(A(n), 1);
        if (OP(B(n)) == N_NEG) { pstr(" - "); pr(A(B(n)), 2); }
        else { pstr(" + "); pr(B(n), 1); }
        break;
    case N_SUB: pr(A(n), 1); pstr(" - "); pr(B(n), 2); break;
    case N_NEG: pch('-'); pr(A(n), 2); break;
    case N_MUL: pmul(n); break;
    case N_DIV: pr(A(n), 2); pch('/'); pr(B(n), 3); break;
    case N_POW: {
        int b = A(n), e = B(n), bp = prec(b) < 5;
        if (bp) pch('(');
        pr(b, 0);
        if (bp) pch(')');
        if (OP(e) == N_NUM && V(e) == 2) pstr(G_SQ);
        else if (OP(e) == N_NUM && V(e) == 3) pstr(G_CUBE);
        else {
            int ep = prec(e) < 5;
            pch('^');
            if (ep) pch('(');
            pr(e, 0);
            if (ep) pch(')');
        }
        break;
    }
    case N_FN:
        if (FN_(n) == F_ABS) { pch('|'); pr(A(n), 0); pch('|'); }
        else { pstr(fprint[FN_(n)]); pch('('); pr(A(n), 0); pch(')'); }
        break;
    }
    if (par) pch(')');
}
void sym_print(int n, char *buf, int max)
{
    ob = buf; omax = max; olen = 0;
    if (serr) pstr("(too big to work out)");
    else pr(n, 0);
    ob[olen] = 0;
}

/* ================= integration ================= */
static const real xs[12] = {0.1173L, 0.2391L, 0.3711L, 0.5323L, 0.7213L, 0.9137L,
                            1.1379L, 1.6107L, 2.2903L, 2.8771L, -0.6113L, -1.7291L};

static int lin(int g, real *p, real *q)          /* g = p x + q ? */
{
    int ps = psp, d;
    real *c = palloc();
    if (!c) return 0;
    d = pconv(g, c);
    psp = ps;
    if (d != 1) return 0;
    *p = c[1]; *q = c[0];
    return 1;
}
static int ione(int b, real e)                    /* integral of b^e */
{
    real p, q;
    int x = X_(), ps = psp;
    if (OP(b) == N_X) {
        if (near(e, -1)) return FNC(F_LN, FNC(F_ABS, x));
        return MUL(NUM(1 / (e + 1)), POW(x, NUM(e + 1)));
    }
    if (lin(b, &p, &q)) {
        if (near(e, -1)) return MUL(NUM(1 / p), FNC(F_LN, FNC(F_ABS, b)));
        return MUL(NUM(1 / (p * (e + 1))), POW(b, NUM(e + 1)));
    }
    if (OP(b) == N_FN && lin(A(b), &p, &q)) {
        int g = A(b), f = FN_(b);
        real k = 1 / p;
        if (near(e, 1)) switch (f) {
            case F_SIN: return MUL(NUM(-k), FNC(F_COS, g));
            case F_COS: return MUL(NUM(k), FNC(F_SIN, g));
            case F_TAN: return MUL(NUM(-k), FNC(F_LN, FNC(F_ABS, FNC(F_COS, g))));
            case F_SEC: return MUL(NUM(k), FNC(F_LN, FNC(F_ABS, ADD(FNC(F_SEC, g), FNC(F_TAN, g)))));
            case F_CSC: return MUL(NUM(-k), FNC(F_LN, FNC(F_ABS, ADD(FNC(F_CSC, g), FNC(F_COT, g)))));
            case F_COT: return MUL(NUM(k), FNC(F_LN, FNC(F_ABS, FNC(F_SIN, g))));
            case F_LN: return MUL(NUM(k), SUB(MUL(g, FNC(F_LN, g)), g));
            case F_ATAN: return MUL(NUM(k), SUB(MUL(g, FNC(F_ATAN, g)), MUL(NUM(0.5L), FNC(F_LN, ADD(NUM(1), POW(g, NUM(2)))))));
            case F_ASIN: return MUL(NUM(k), ADD(MUL(g, FNC(F_ASIN, g)), FNC(F_SQRT, SUB(NUM(1), POW(g, NUM(2))))));
            case F_ACOS: return MUL(NUM(k), SUB(MUL(g, FNC(F_ACOS, g)), FNC(F_SQRT, SUB(NUM(1), POW(g, NUM(2))))));
        }
        if (near(e, 2)) switch (f) {
            case F_SEC: return MUL(NUM(k), FNC(F_TAN, g));
            case F_CSC: return MUL(NUM(-k), FNC(F_COT, g));
            case F_SIN: return SUB(MUL(NUM(0.5L), x), MUL(NUM(k / 4), FNC(F_SIN, MUL(NUM(2), g))));
            case F_COS: return ADD(MUL(NUM(0.5L), x), MUL(NUM(k / 4), FNC(F_SIN, MUL(NUM(2), g))));
            case F_TAN: return SUB(MUL(NUM(k), FNC(F_TAN, g)), x);
            case F_COT: return SUB(MUL(NUM(-k), FNC(F_COT, g)), x);
        }
        if (near(e, -1)) switch (f) {
            case F_SIN: return ione(FNC(F_CSC, g), 1);
            case F_COS: return ione(FNC(F_SEC, g), 1);
            case F_TAN: return ione(FNC(F_COT, g), 1);
            case F_COT: return ione(FNC(F_TAN, g), 1);
            case F_SEC: return ione(FNC(F_COS, g), 1);
            case F_CSC: return ione(FNC(F_SIN, g), 1);
        }
        if (near(e, -2)) switch (f) {
            case F_COS: return ione(FNC(F_SEC, g), 2);
            case F_SIN: return ione(FNC(F_CSC, g), 2);
        }
        return -1;
    }
    if (OP(b) == N_POW && !sym_has(A(b), N_X) && lin(B(b), &p, &q)) {
        int a = A(b), ex = near(e, 1) ? b : POW(a, MUL(NUM(e), B(b)));
        real k = p * e;
        if (OP(a) == N_E) return MUL(NUM(1 / k), ex);
        if (fabsl(sym_eval(a, 0, 0) - 1) < 1e-12L) return -1;
        return DIV(ex, MUL(NUM(k), FNC(F_LN, a)));
    }
    {   /* 1/(A + Bx^2) and 1/sqrt(A - Bx^2) */
        real *c = palloc();
        int d = c ? pconv(b, c) : -1;
        real c0 = c ? c[0] : 0, c1 = c ? c[1] : 0, c2 = c ? c[2] : 0;
        psp = ps;
        if (d == 2 && near(c1, 0)) {
            if (near(e, -1) && c0 > 0 && c2 > 0)
                return MUL(NUM(1 / sqrtl(c0 * c2)), FNC(F_ATAN, MUL(NUM(sqrtl(c2 / c0)), x)));
            if (near(e, -0.5L) && c0 > 0 && c2 < 0)
                return MUL(NUM(1 / sqrtl(-c2)), FNC(F_ASIN, MUL(NUM(sqrtl(-c2 / c0)), x)));
        }
    }
    return -1;
}

static int ratio_const(int R, int gp, real *k)   /* is R / g' a constant? (R < 0 means 1) */
{
    int i, cnt = 0;
    real r0 = 0;
    for (i = 0; i < 12; i++) {
        real nu = R < 0 ? 1 : sym_eval(R, xs[i], 0), de = sym_eval(gp, xs[i], 0), r;
        if (is_bad(nu) || is_bad(de) || de == 0) continue;
        r = nu / de;
        if (is_bad(r)) continue;
        if (cnt == 0) r0 = r;
        else if (fabsl(r - r0) > 1e-9L * (1 + fabsl(r0))) return 0;
        cnt++;
    }
    if (cnt < 3 || r0 == 0) return 0;
    *k = r0;
    return 1;
}

#define MXF 6
static int iusub(const int16_t *xb, const real *xe, int nx)
{
    int i, j, cand;
    for (i = 0; i < nx; i++) {
        int b = xb[i];
        real e = xe[i];
        for (cand = 0; cand < 3; cand++) {
            int g, gp, R = -1, ob_, F;
            real k;
            if (cand == 0) { if (OP(b) == N_X) continue; g = b; ob_ = X_(); }
            else if (cand == 1) { if (OP(b) != N_FN) continue; g = A(b); ob_ = FNC(FN_(b), X_()); }
            else { if (OP(b) != N_POW || sym_has(A(b), N_X)) continue; g = B(b); ob_ = POW(A(b), X_()); }
            if (OP(g) == N_X) continue;
            gp = simp2(sym_diff(g, N_X));
            {
                int b0 = fsp;
                for (j = 0; j < nx; j++) if (j != i) padd(xb[j], xe[j], b0);
                if (fsp > b0) R = pbuild(b0, 1);
                fsp = b0;
            }
            if (!ratio_const(R, gp, &k)) continue;
            F = ione(ob_, e);
            if (F < 0) continue;
            return MUL(NUM(k), sym_subst(F, g));
        }
    }
    return -1;
}

static int ipair(const int16_t *xb, const real *xe)
{
    int i;
    for (i = 0; i < 2; i++) {
        int a = xb[i], b = xb[1 - i];
        real ea = xe[i], eb = xe[1 - i], p, q;
        if (near(ea, 1) && near(eb, 1) && OP(a) == N_FN && OP(b) == N_FN && eqn(A(a), A(b)) && lin(A(a), &p, &q)) {
            if (FN_(a) == F_SEC && FN_(b) == F_TAN) return MUL(NUM(1 / p), a);
            if (FN_(a) == F_CSC && FN_(b) == F_COT) return MUL(NUM(-1 / p), a);
        }
        if (OP(a) == N_X && OP(b) == N_FN && FN_(b) == F_LN && OP(A(b)) == N_X && near(eb, 1) && !near(ea, -1)) {
            real m = ea + 1;
            int x = X_();
            return MUL(POW(x, NUM(m)), SUB(MUL(NUM(1 / m), FNC(F_LN, x)), NUM(1 / (m * m))));
        }
        if (near(eb, 1)) {                         /* polynomial times e^g, sin g or cos g: tabular method */
            int kind = -1, g = -1;
            if (OP(b) == N_POW && OP(A(b)) == N_E && lin(B(b), &p, &q)) { kind = 0; g = B(b); }
            else if (OP(b) == N_FN && (FN_(b) == F_SIN || FN_(b) == F_COS) && lin(A(b), &p, &q)) {
                kind = FN_(b) == F_SIN ? 1 : 2; g = A(b);
            }
            if (kind >= 0) {
                int ps = psp, d, j, m, acc = -1;
                real *c = palloc(), *dc = palloc();
                d = dc ? pconv(mkpow(a, ea), c) : -1;
                if (d >= 1 && d <= 8) {
                    for (m = 0; m <= PDEG; m++) dc[m] = c[m];
                    for (j = 0; j <= d; j++) {
                        int P = poly_build(dc, d - j), I, nI = (j + 1) % 4, term;
                        real s = (j % 2) ? -1 : 1, sc = 1;
                        for (m = 0; m <= j; m++) sc /= p;
                        if (kind == 0) I = POW(node(N_E, 0, 0, 0, 0), g);
                        else if (kind == 1) {          /* repeated integrals of sin: -cos, -sin, cos, sin */
                            I = FNC((nI == 1 || nI == 3) ? F_COS : F_SIN, g);
                            if (nI == 1 || nI == 2) s = -s;
                        } else {                       /* of cos: sin, -cos, -sin, cos */
                            I = FNC((nI == 1 || nI == 3) ? F_SIN : F_COS, g);
                            if (nI == 2 || nI == 3) s = -s;
                        }
                        term = MUL(NUM(s * sc), MUL(P, I));
                        acc = acc < 0 ? term : ADD(acc, term);
                        for (m = 0; m < d - j; m++) dc[m] = dc[m + 1] * (m + 1);
                        dc[d - j] = 0;
                    }
                    psp = ps;
                    return acc;
                }
                psp = ps;
            }
        }
    }
    return -1;
}

static int integ(int n);
static int iprod(int n)
{
    int b0 = fsp, i, j, nx = 0, K, r = -1;
    int16_t xb[MXF];
    real xe[MXF], k = 1;
    pcol_s(n, 1, b0, &k);
    j = b0;
    for (i = b0; i < fsp; i++) {
        if (sym_has(fb[i], N_X)) {
            if (nx >= MXF) { fsp = b0; return -1; }
            xb[nx] = fb[i]; xe[nx] = fe[i]; nx++;
        } else { fb[j] = fb[i]; fe[j] = fe[i]; j++; }
    }
    fsp = j;
    K = pbuild(b0, k);
    fsp = b0;
    if (nx == 0) return MUL(K, X_());
    if (nx == 1) r = ione(xb[0], xe[0]);
    if (r < 0 && nx == 2) r = ipair(xb, xe);
    if (r < 0) r = iusub(xb, xe, nx);
    if (r < 0) return -1;
    return MUL(K, r);
}
static int integ(int n)
{
    int a, b, r, ps = psp, d, k;
    real *c, *o;
    if (LOWSTACK()) return -1;
    if (serr) return -1;
    if (!sym_has(n, N_X)) return MUL(n, X_());
    switch (OP(n)) {
    case N_ADD: case N_SUB:
        a = integ(A(n));
        if (a < 0) return -1;
        b = integ(B(n));
        if (b < 0) return -1;
        return sym_mk(OP(n), a, b);
    case N_NEG:
        a = integ(A(n));
        return a < 0 ? -1 : NEG(a);
    }
    r = iprod(n);
    if (r >= 0) return r;
    c = palloc(); o = palloc();
    if (o && (d = pconv(n, c)) >= 0 && d < PDEG) {
        o[0] = 0;
        for (k = 0; k <= d; k++) o[k + 1] = c[k] / (k + 1);
        r = poly_build(o, d + 1);
        psp = ps;
        return r;
    }
    psp = ps;
    return -1;
}
int sym_integ(int n)
{
    int F, D, i, cnt = 0;
    fsp = tsp = psp = 0;
    if (serr) return -1;
    F = integ(n);
    if (F < 0 || serr) return -1;
    F = simp2(F);
    D = simp2(sym_diff(F, N_X));
    if (serr) return -1;
    for (i = 0; i < 12; i++) {                      /* only keep it if its derivative matches */
        real a = sym_eval(D, xs[i], 0), b = sym_eval(n, xs[i], 0);
        if (is_bad(a) || is_bad(b)) continue;
        if (fabsl(a - b) > 1e-7L * (1 + fabsl(b))) return -1;
        cnt++;
    }
    return cnt >= 3 ? F : -1;
}
