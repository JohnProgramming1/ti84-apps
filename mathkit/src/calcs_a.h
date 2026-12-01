/* Calculator, Algebra, Lines & Points, Sequences & Series */

/* ================= calculator ================= */
static void f_calc(const In *in, Out *o)
{
    real v = in->v[0];
    int32_t p, q;
    nl(o); S(o, "=\t"); N(o, v);
    if (is_bad(v)) return;
    if (num_frac(clean(v), &p, &q) && q > 1) {
        nl(o); S(o, "=\t"); I(o, p); S(o, "/"); I(o, q);
        if (p > q || -p > q) {
            int32_t w = p / q, r = p % q;
            if (r < 0) r = -r;
            nl(o); S(o, "=\t"); I(o, w); S(o, " and "); I(o, r); S(o, "/"); I(o, q);
        }
    } else if (!is_int(v) && is_int(v * v) && v * v < 2e9L) {
        nl(o); S(o, "=\t"); if (v < 0) S(o, "-"); SQRTX(o, v * v);
    }
}
const Calc calculator_calc = {
    "Calculator", "Type any expression", "[math] = " G_SQRT "   [x" G_SQ "] = squared", 1, 0,
    {"Expr"}, {0}, {T_CALC}, f_calc};

/* ================= algebra ================= */
static void f_solve(const In *in, Out *o)
{
    const char *L = in->txt[0], *R = in->txt[1];
    real roots[6], prevx = 0, prevf = 0, x, a, b, fx;
    int n = 0, i, k, allzero = 1, have = 0, more = 0;
    for (i = 0; i <= 400; i++) {
        x = -50 + 0.25L * i;
        if (!expr_eval(L, x, 1, &a) || !expr_eval(R, x, 1, &b)) return;
        fx = a - b;
        if (is_bad(fx)) { have = 0; allzero = 0; continue; }
        if (absr(fx) > 1e-10L) allzero = 0;
        if (absr(fx) < 1e-11L) {
            if (n < 6) roots[n++] = x; else more = 1;
        } else if (have && absr(prevf) >= 1e-11L && ((prevf < 0) != (fx < 0))) {
            real lo = prevx, hi = x, flo = prevf, mid = 0, fm = 0;
            for (k = 0; k < 60; k++) {
                mid = (lo + hi) / 2;
                expr_eval(L, mid, 1, &a); expr_eval(R, mid, 1, &b);
                fm = a - b;
                if (is_bad(fm)) break;
                if ((fm < 0) == (flo < 0)) { lo = mid; flo = fm; } else hi = mid;
            }
            if (!is_bad(fm) && absr(fm) < 1e-6L) {
                if (n < 6) roots[n++] = mid; else more = 1;
            }
        }
        prevx = x; prevf = fx; have = 1;
    }
    if (allzero) { MSG(o, "True for every x (identity)"); return; }
    if (n == 0) { MSG(o, "No solution found from -50 to 50"); return; }
    for (i = 0; i < n; i++) LV(o, "x", roots[i]);
    if (more) MSG(o, "(more solutions exist)");
}

static int32_t g3(int32_t a, int32_t b, int32_t c) { return (int32_t)gcd64(gcd64(a, b), c); }

static void f_quad(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1], c = in->v[2], D, h, kk;
    char t[64];
    int plain = 0;
    if (a == 0) {
        MSG(o, "a = 0: a line, not a quadratic");
        if (b != 0) LV(o, "x", -c / b);
        return;
    }
    D = clean(b * b - 4 * a * c);
    LV(o, "Discriminant", D);
    if (is_int(a) && is_int(b) && is_int(c) && absr(D) < 1e8L && absr(a) < 1e6L && absr(b) < 1e6L) {
        int32_t A = (int32_t)(2 * a), B = (int32_t)(-b), k = 0, m = 1, g;
        if (D != 0) simplify_root((int32_t)(absr(D) + 0.5L), 2, &k, &m);
        nl(o); S(o, "x\t");
        if (D >= 0 && m == 1) {
            plain = 1;
            Q(o, (real)(B + k) / A);
            if (k) { S(o, ", "); Q(o, (real)(B - k) / A); }
        } else {
            int paren;
            g = g3(B, k, A);
            B /= g; k /= g; A /= g;
            if (A < 0) { A = -A; B = -B; }
            paren = A != 1 && B != 0;
            if (paren) S(o, "(");
            if (B) { I(o, B); S(o, " " G_PM " "); } else S(o, G_PM);
            if (k != 1 || (m == 1 && D >= 0)) I(o, k);
            if (D < 0) S(o, "i");
            if (m != 1) { S(o, G_SQRT); I(o, m); }
            if (paren) S(o, ")");
            if (A != 1) { S(o, "/"); I(o, A); }
        }
    }
    if (!plain) { nl(o); S(o, "x " G_APX "\t"); }
    if (plain) {
        /* exact line already shows them */
    } else if (D >= 0) {
        real s = sqrtl(D);
        N(o, (-b + s) / (2 * a));
        if (D > 0) { S(o, ", "); N(o, (-b - s) / (2 * a)); }
    } else {
        N(o, -b / (2 * a)); S(o, " " G_PM " "); N(o, absr(sqrtl(-D) / (2 * a))); S(o, "i");
    }
    h = clean(-b / (2 * a)); kk = clean(c - b * b / (4 * a));
    nl(o); S(o, "Vertex\t("); Q(o, h); S(o, ", "); Q(o, kk); S(o, ")");
    nl(o); S(o, "Vertex form\t");
    if (a == -1) S(o, "-");
    else if (a != 1) {
        num_nice(a, t);
        if (strchr(t, '/')) { S(o, "("); S(o, t); S(o, ")"); } else S(o, t);
    }
    if (h == 0) S(o, "x" G_SQ);
    else { S(o, "(x "); S(o, h > 0 ? "- " : "+ "); Q(o, absr(h)); S(o, ")" G_SQ); }
    if (kk != 0) { S(o, kk > 0 ? " + " : " - "); Q(o, absr(kk)); }
    {
        Poly p; Fact f;
        real v[3];
        v[0] = a; v[1] = b; v[2] = c;
        if (poly_from_list(v, 3, &p)) {
            poly_factor(&p, &f);
            if (f.nlin) { fact_str(&f, t, sizeof t); LS(o, "Factored", t); }
            else LS(o, "Factored", "does not factor");
        }
    }
}

static void f_factor(const In *in, Out *o)
{
    Poly p; Fact f;
    char t[80];
    real r[PMAX + 2];
    int n;
    if (!poly_from_list(in->list[0], in->ln[0], &p)) { MSG(o, "Needs whole-number coefficients"); MSG(o, "(up to 9 of them)"); return; }
    if (p.deg < 1) { MSG(o, "Enter at least 2 coefficients"); return; }
    poly_str(&p, t, sizeof t);
    LONG(o, "f(x)", t);
    poly_factor(&p, &f);
    fact_str(&f, t, sizeof t);
    LONG(o, "=", t);
    if (f.nlin == 0 && f.nrest == 1 && (f.content == 1 || f.content == -1)) MSG(o, "Does not factor over the rationals");
    n = fact_roots(&f, r, PMAX + 2);
    LIST(o, "Real zeros", r, n);
}

static int rlist(const real *v, int n, real *c)   /* highest-first list -> c[i] of x^i; returns degree */
{
    int i, d;
    for (i = 0; i < n; i++) c[n - 1 - i] = v[i];
    d = n - 1;
    while (d > 0 && c[d] == 0) d--;
    return d;
}

static void f_polymul(const In *in, Out *o)
{
    real a[MAXL], b[MAXL], r[20];
    char t[90];
    int da, db, i, j;
    if (in->ln[0] > 9 || in->ln[1] > 9) { MSG(o, "Up to 9 coefficients each"); return; }
    da = rlist(in->list[0], in->ln[0], a); db = rlist(in->list[1], in->ln[1], b);
    for (i = 0; i < 20; i++) r[i] = 0;
    for (i = 0; i <= da; i++)
        for (j = 0; j <= db; j++) r[i + j] += a[i] * b[j];
    rpoly_str(r, da + db, t, sizeof t);
    LONG(o, "Product", t);
}

static void f_polydiv(const In *in, Out *o)
{
    real a[MAXL], b[MAXL], q[MAXL];
    char t[90];
    int da, db, i, k;
    if (in->ln[0] > 12 || in->ln[1] > 12) { MSG(o, "Up to 12 coefficients each"); return; }
    da = rlist(in->list[0], in->ln[0], a); db = rlist(in->list[1], in->ln[1], b);
    if (db == 0 && b[0] == 0) { MSG(o, "Cannot divide by 0"); return; }
    for (i = 0; i < MAXL; i++) q[i] = 0;
    for (k = da - db; k >= 0; k--) {
        real f = a[k + db] / b[db];
        q[k] = f;
        for (i = 0; i <= db; i++) a[k + i] -= f * b[i];
        a[k + db] = 0;
    }
    rpoly_str(q, da - db < 0 ? 0 : da - db, t, sizeof t);
    LONG(o, "Quotient", t);
    k = db - 1 < 0 ? 0 : (db - 1 > da ? da : db - 1);
    rpoly_str(a, k, t, sizeof t);
    LONG(o, "Remainder", t);
    if (!strcmp(t, "0")) MSG(o, "Divides evenly: it is a factor");
}

static void f_system(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1], c = in->v[2], d = in->v[3], e = in->v[4], f = in->v[5];
    real det = a * e - b * d;
    if (absr(det) > 1e-12L) {
        LV(o, "x", (c * e - b * f) / det);
        LV(o, "y", (a * f - c * d) / det);
    } else if (absr(a * f - c * d) < 1e-12L && absr(c * e - b * f) < 1e-12L) {
        MSG(o, "Infinitely many solutions (same line)");
    } else {
        MSG(o, "No solution (parallel lines)");
    }
}

static void f_radical(const In *in, Out *o)
{
    real n = in->v[0], k = in->v[1];
    int32_t a, b, kk;
    int neg = n < 0;
    if (!is_int(n) || !is_int(k) || k < 2 || k > 30 || absr(n) > 1e9L) { MSG(o, "Use whole numbers (index 2 or more)"); return; }
    kk = (int32_t)(k + 0.5L);
    if (neg && kk % 2 == 0 && kk != 2) { MSG(o, "No real answer (even root of a negative)"); return; }
    simplify_root((int32_t)(absr(n) + 0.5L), kk, &a, &b);
    nl(o); S(o, "Exact\t");
    if (kk == 2) {
        if (b == 1 || a == 0) { I(o, a); if (neg) S(o, "i"); }
        else { if (a != 1) I(o, a); if (neg) S(o, "i"); S(o, G_SQRT); I(o, b); }
    } else {
        if (neg) S(o, "-");
        if (b == 1) I(o, a);
        else { if (a != 1) { I(o, a); S(o, " " G_DOT " "); } S(o, "["); I(o, kk); S(o, "]" G_SQRT); I(o, b); }
    }
    if (!(neg && kk == 2)) {
        real v = powl(absr(n), 1 / k);
        LV(o, "Decimal", neg ? -v : v);
    }
}

static void f_evalx(const In *in, Out *o)
{
    real v;
    if (!expr_eval(in->txt[0], in->v[1], 1, &v)) return;
    LV(o, "f(x)", v);
}

static void f_table(const In *in, Out *o)
{
    int i;
    for (i = 0; i < 6; i++) {
        real x = in->v[1] + i * in->v[2], v;
        if (!expr_eval(in->txt[0], x, 1, &v)) return;
        nl(o); S(o, "x = "); Q(o, x); S(o, "\t"); N(o, v);
    }
}

static const Calc algebra[] = {
    {"Solve an equation", "left side = right side", "[X,T," G_THETA ",n] types x.  Enter to solve.", 2, F_ONENTER,
     {"Left", "Right"}, {0, "0"}, {T_EXPR, T_EXPR}, f_solve},
    {"Quadratic solver", "ax" G_SQ " + bx + c = 0", 0, 3, 0,
     {"a", "b", "c"}, {0}, {T_NUM, T_NUM, T_NUM}, f_quad},
    {"Factor a polynomial", "Coefficients, highest power first", "x" G_SQ "-5x+6 is typed 1,-5,6", 1, 0,
     {"Coeffs"}, {0}, {T_LIST}, f_factor},
    {"Multiply polynomials", "Coefficients, highest power first", "(x+2)(x-3) is 1,2 and 1,-3", 2, 0,
     {"First", "Second"}, {0}, {T_LIST, T_LIST}, f_polymul},
    {"Divide polynomials", "top / bottom = quotient, remainder", "Coefficients, highest power first", 2, 0,
     {"Top", "Bottom"}, {0}, {T_LIST, T_LIST}, f_polydiv},
    {"System of 2 equations", "ax + by = c   and   dx + ey = f", 0, 6, 0,
     {"a", "b", "c", "d", "e", "f"}, {0}, {T_NUM, T_NUM, T_NUM, T_NUM, T_NUM, T_NUM}, f_system},
    {"Simplify a radical", "Pulls perfect powers out of a root", "Index 2 = square root, 3 = cube root", 2, 0,
     {"Number under the root", "Index"}, {0, "2"}, {T_NUM, T_NUM}, f_radical},
    {"Evaluate f(x)", "Plug a value into an expression", "[X,T," G_THETA ",n] types x", 2, 0,
     {"f(x) =", "x"}, {0}, {T_EXPR, T_NUM}, f_evalx},
    {"Table of values", "Six rows starting at x", "[X,T," G_THETA ",n] types x", 3, 0,
     {"f(x) =", "Start x", "Step"}, {0, "0", "1"}, {T_EXPR, T_NUM, T_NUM}, f_table},
};

/* ================= lines and points ================= */
static void f_twopts(const In *in, Out *o)
{
    real x1 = in->v[0], y1 = in->v[1], x2 = in->v[2], y2 = in->v[3];
    real dx = x2 - x1, dy = y2 - y1, d2 = dx * dx + dy * dy;
    if (dx == 0 && dy == 0) { MSG(o, "Those are the same point"); return; }
    if (dx == 0) { LS(o, "Slope", "undefined (vertical)"); nl(o); S(o, "Equation\tx = "); Q(o, x1); }
    else {
        LV(o, "Slope", dy / dx);
        LINE(o, "Equation", dy / dx, y1 - dy / dx * x1);
    }
    if (is_int(x1) && is_int(y1) && is_int(x2) && is_int(y2) && dx != 0 && absr(dx) < 1e6L && absr(dy) < 1e6L) {
        int64_t A = (int64_t)dy, B = (int64_t)-dx, C = (int64_t)(dy * x1 - dx * y1), g = gcd64(gcd64(A, B), C);
        if (g) { A /= g; B /= g; C /= g; }
        if (A < 0 || (A == 0 && B < 0)) { A = -A; B = -B; C = -C; }
        nl(o); S(o, "Standard\t");
        if (A) { if (A != 1) I(o, A); S(o, "x"); }
        if (B) {
            if (A) S(o, B > 0 ? " + " : " - "); else if (B < 0) S(o, "-");
            if (B != 1 && B != -1) I(o, B > 0 ? B : -B);
            S(o, "y");
        }
        S(o, " = "); I(o, C);
    }
    nl(o); S(o, "Distance\t");
    if (SQRTX(o, d2)) { S(o, " = "); N(o, sqrtl(d2)); }
    else if (!is_int(d2) || d2 > 1e8L) N(o, sqrtl(d2));
    nl(o); S(o, "Midpoint\t("); Q(o, (x1 + x2) / 2); S(o, ", "); Q(o, (y1 + y2) / 2); S(o, ")");
}

static void f_ptslope(const In *in, Out *o)
{
    real x1 = in->v[0], y1 = in->v[1], m = in->v[2], b = y1 - m * x1;
    LINE(o, "Equation", m, b);
    LV(o, "y-intercept", b);
    if (m != 0) LV(o, "x-intercept", -b / m); else LS(o, "x-intercept", b == 0 ? "every x" : "none");
}

static void f_intersect(const In *in, Out *o)
{
    real m1 = in->v[0], b1 = in->v[1], m2 = in->v[2], b2 = in->v[3];
    if (m1 == m2) { MSG(o, b1 == b2 ? "Same line: infinitely many points" : "Parallel lines: no intersection"); return; }
    {
        real x = (b2 - b1) / (m1 - m2);
        LV(o, "x", x);
        LV(o, "y", m1 * x + b1);
        if (absr(m1 * m2 + 1) < 1e-12L) MSG(o, "The lines are perpendicular");
    }
}

static void f_parperp(const In *in, Out *o)
{
    real m = in->v[0], x1 = in->v[1], y1 = in->v[2];
    LINE(o, "Parallel", m, y1 - m * x1);
    if (m == 0) { nl(o); S(o, "Perpendicular\tx = "); Q(o, x1); }
    else {
        LINE(o, "Perpendicular", -1 / m, y1 + x1 / m);
        LV(o, "Perp. slope", -1 / m);
    }
}

static const Calc lines[] = {
    {"Line through two points", "m = (y2 - y1) / (x2 - x1)", 0, 4, 0,
     {"x1", "y1", "x2", "y2"}, {0}, {T_NUM, T_NUM, T_NUM, T_NUM}, f_twopts},
    {"Point and slope", "y - y1 = m(x - x1)", 0, 3, 0,
     {"x1", "y1", "Slope m"}, {0}, {T_NUM, T_NUM, T_NUM}, f_ptslope},
    {"Where two lines cross", "y = m1 x + b1  and  y = m2 x + b2", 0, 4, 0,
     {"m1", "b1", "m2", "b2"}, {0}, {T_NUM, T_NUM, T_NUM, T_NUM}, f_intersect},
    {"Parallel and perpendicular", "Lines through a point", "Perpendicular slope = -1/m", 3, 0,
     {"Slope of the line", "Point x", "Point y"}, {0}, {T_NUM, T_NUM, T_NUM}, f_parperp},
};

/* ================= sequences and series ================= */
static void first_terms(Out *o, real a, real d, real r, int geo)
{
    int i;
    nl(o); S(o, "First 5\t");
    for (i = 0; i < 5; i++) {
        if (i) S(o, ", ");
        Q(o, a);
        a = geo ? a * r : a + d;
    }
}

static void arith_rule(Out *o, real a1, real d)
{
    char t[24];
    real c = clean(a1 - d);
    nl(o); S(o, "Rule\ta(n) = ");
    if (d == 0) { Q(o, a1); return; }
    if (d == -1) S(o, "-");
    else if (d != 1) {
        num_nice(d, t);
        if (strchr(t, '/')) { S(o, "("); S(o, t); S(o, ")"); } else S(o, t);
    }
    S(o, "n");
    if (c != 0) { S(o, c > 0 ? " + " : " - "); Q(o, absr(c)); }
}

static void geo_rule(Out *o, real a1, real r)
{
    nl(o); S(o, "Rule\ta(n) = "); Q(o, a1); S(o, "("); Q(o, r); S(o, ")^(n-1)");
}

static void f_arith(const In *in, Out *o)
{
    real a1 = in->v[0], d = in->v[1], n = in->v[2], an = a1 + (n - 1) * d;
    if (!is_int(n) || n < 1) { MSG(o, "n must be a whole number, 1 or more"); return; }
    LV(o, "Term a(n)", an);
    LV(o, "Sum S(n)", n * (a1 + an) / 2);
    arith_rule(o, a1, d);
    first_terms(o, a1, d, 0, 0);
}

static void f_arith2(const In *in, Out *o)
{
    real k = in->v[0], ak = in->v[1], m = in->v[2], am = in->v[3], d, a1;
    if (k == m) { MSG(o, "The two positions must be different"); return; }
    d = (am - ak) / (m - k); a1 = ak - (k - 1) * d;
    LV(o, "Difference d", d);
    LV(o, "First term", a1);
    arith_rule(o, a1, d);
    first_terms(o, a1, d, 0, 0);
}

static real rpow(real r, real n)   /* r^n for whole n */
{
    real v = 1;
    long i, k = (long)(n < 0 ? -n : n);
    for (i = 0; i < k && i < 100000; i++) v *= r;
    return n < 0 ? 1 / v : v;
}

static void f_geo(const In *in, Out *o)
{
    real a1 = in->v[0], r = in->v[1], n = in->v[2];
    if (!is_int(n) || n < 1 || n > 5000) { MSG(o, "n must be a whole number, 1 to 5000"); return; }
    LV(o, "Term a(n)", a1 * rpow(r, n - 1));
    LV(o, "Sum S(n)", r == 1 ? a1 * n : a1 * (1 - rpow(r, n)) / (1 - r));
    if (absr(r) < 1) LV(o, "Infinite sum", a1 / (1 - r));
    else LS(o, "Infinite sum", "none (diverges)");
    geo_rule(o, a1, r);
    first_terms(o, a1, 0, r, 1);
}

static void f_geo2(const In *in, Out *o)
{
    real k = in->v[0], ak = in->v[1], m = in->v[2], am = in->v[3], gap, ratio, r, a1;
    if (!is_int(k) || !is_int(m) || k == m || ak == 0) { MSG(o, "Need two different whole positions"); return; }
    gap = m - k; ratio = am / ak;
    if (ratio < 0 && ((long)absr(gap)) % 2 == 0) { MSG(o, "No real ratio fits those terms"); return; }
    r = powl(absr(ratio), 1 / gap);
    if (ratio < 0) r = -r;
    a1 = ak / rpow(r, k - 1);
    LV(o, "Ratio r", r);
    LV(o, "First term", a1);
    if (ratio > 0 && ((long)absr(gap)) % 2 == 0) MSG(o, "(r could also be negative)");
    geo_rule(o, a1, r);
    first_terms(o, a1, 0, r, 1);
}

static void f_recur(const In *in, Out *o)
{
    real a = in->v[0], m = in->v[1], k = in->v[2], n = in->v[3], sum = 0, t = a;
    long i, cnt;
    if (!is_int(n) || n < 1 || n > 2000) { MSG(o, "n must be a whole number, 1 to 2000"); return; }
    cnt = (long)(n + 0.5L);
    nl(o); S(o, "First 5\t");
    for (i = 1; i <= cnt || i <= 5; i++) {
        if (i <= 5) { if (i > 1) S(o, ", "); Q(o, t); }
        if (i <= cnt) sum += t;
        if (i == cnt) { a = t; }
        t = m * t + k;
    }
    LV(o, "Term a(n)", a);
    LV(o, "Sum S(n)", sum);
}

static void f_identify(const In *in, Out *o)
{
    const real *t = in->list[0];
    int n = in->ln[0], i, ar = 1, ge = 1, qd = 1, fib = 1;
    real d, r = 0, tol, sd;
    char buf[64];
    if (n < 3) { MSG(o, "Enter at least 3 terms"); return; }
    d = t[1] - t[0];
    tol = 1e-9L * (1 + absr(t[n - 1]));
    for (i = 1; i < n; i++) if (absr(t[i] - t[i - 1] - d) > tol) ar = 0;
    for (i = 0; i < n; i++) if (t[i] == 0) ge = 0;
    if (ge) {
        r = t[1] / t[0];
        for (i = 1; i < n; i++) if (absr(t[i] / t[i - 1] - r) > 1e-9L * (1 + absr(r))) ge = 0;
    }
    if (ar) {
        LS(o, "Type", "arithmetic");
        LV(o, "Difference d", d);
        arith_rule(o, t[0], d);
        nl(o); S(o, "Next 3\t");
        for (i = 0; i < 3; i++) { if (i) S(o, ", "); Q(o, t[n - 1] + (i + 1) * d); }
        return;
    }
    if (ge) {
        real v = t[n - 1];
        LS(o, "Type", "geometric");
        LV(o, "Ratio r", r);
        geo_rule(o, t[0], r);
        nl(o); S(o, "Next 3\t");
        for (i = 0; i < 3; i++) { v *= r; if (i) S(o, ", "); Q(o, v); }
        return;
    }
    if (n >= 4) {
        sd = t[2] - 2 * t[1] + t[0];
        for (i = 2; i < n; i++) if (absr(t[i] - 2 * t[i - 1] + t[i - 2] - sd) > tol) qd = 0;
    } else qd = 0;
    if (qd) {
        real c[3], a = sd / 2, b = (t[1] - t[0]) - 3 * a;
        char *x;
        c[2] = a; c[1] = b; c[0] = t[0] - a - b;
        rpoly_str(c, 2, buf, sizeof buf);
        for (x = buf; *x; x++) if (*x == 'x') *x = 'n';
        LS(o, "Type", "quadratic");
        LV(o, "2nd difference", sd);
        nl(o); S(o, "Rule\ta(n) = "); S(o, buf);
        nl(o); S(o, "Next 3\t");
        for (i = 1; i <= 3; i++) { real k = n + i; if (i > 1) S(o, ", "); Q(o, a * k * k + b * k + c[0]); }
        return;
    }
    for (i = 2; i < n; i++) if (absr(t[i] - t[i - 1] - t[i - 2]) > tol) fib = 0;
    if (fib && n >= 4) {
        real p = t[n - 2], q = t[n - 1], s;
        LS(o, "Type", "adds the last 2 terms");
        nl(o); S(o, "Next 3\t");
        for (i = 0; i < 3; i++) { s = p + q; p = q; q = s; if (i) S(o, ", "); Q(o, s); }
        return;
    }
    MSG(o, "Not arithmetic, geometric or quadratic");
    nl(o); S(o, "Differences\t");
    for (i = 1; i < n && i < 6; i++) { if (i > 1) S(o, ", "); Q(o, t[i] - t[i - 1]); }
}

static void f_sigma(const In *in, Out *o)
{
    real a = in->v[1], b = in->v[2], sum = 0, v;
    long i, lo, hi;
    if (!is_int(a) || !is_int(b) || b < a || b - a > 3000) { MSG(o, "Use whole numbers, at most 3000 apart"); return; }
    lo = (long)(a < 0 ? a - 0.5L : a + 0.5L); hi = (long)(b < 0 ? b - 0.5L : b + 0.5L);
    for (i = lo; i <= hi; i++) {
        if (!expr_eval(in->txt[0], (real)i, 1, &v)) return;
        sum += v;
    }
    LV(o, "Sum", sum);
    nl(o); S(o, "Terms added\t"); I(o, hi - lo + 1);
}

static const Calc sequences[] = {
    {"Arithmetic sequence", "a(n) = a1 + (n-1)d", "S(n) = n(a1 + a(n)) / 2", 3, 0,
     {"First term a1", "Common difference d", "n"}, {0}, {T_NUM, T_NUM, T_NUM}, f_arith},
    {"Arithmetic: from 2 terms", "d = (a(m) - a(k)) / (m - k)", "Example: 3rd term 11, 7th term 27", 4, 0,
     {"Position k", "Term a(k)", "Position m", "Term a(m)"}, {0}, {T_NUM, T_NUM, T_NUM, T_NUM}, f_arith2},
    {"Geometric sequence", "a(n) = a1 r^(n-1)", "S(n) = a1(1 - r^n) / (1 - r)", 3, 0,
     {"First term a1", "Common ratio r", "n"}, {0}, {T_NUM, T_NUM, T_NUM}, f_geo},
    {"Geometric: from 2 terms", "r = (a(m) / a(k))^(1/(m-k))", "Example: 2nd term 6, 5th term 162", 4, 0,
     {"Position k", "Term a(k)", "Position m", "Term a(m)"}, {0}, {T_NUM, T_NUM, T_NUM, T_NUM}, f_geo2},
    {"Recursive sequence", "a(n) = m " G_DOT " a(n-1) + k", "Next term = multiply, then add", 4, 0,
     {"First term a1", "Multiply by m", "Then add k", "n"}, {0, "1", "0", 0}, {T_NUM, T_NUM, T_NUM, T_NUM}, f_recur},
    {"Identify a pattern", "Type the terms with commas", "Finds the type, rule and next terms", 1, 0,
     {"Terms"}, {0}, {T_LIST}, f_identify},
    {"Sigma sum", G_SIGMA " of an expression, x = from..to", "[X,T," G_THETA ",n] types x.  Enter to add.", 3, F_ONENTER,
     {"Term", "From", "To"}, {0, "1", 0}, {T_EXPR, T_NUM, T_NUM}, f_sigma},
};

