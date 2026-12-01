/* Tools carried over from MATHKIT (only some are used here). */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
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



/* Rational Expressions, Triangles & Trig, Statistics, Numbers & Money */

/* ================= rational expressions ================= */
static int get_poly(const In *in, int i, Poly *p, Out *o)
{
    if (!poly_from_list(in->list[i], in->ln[i], p)) { MSG(o, "Needs whole-number coefficients"); MSG(o, "(up to 9 per box)"); return 0; }
    return 1;
}

/* cancel common factors; g gets what was cancelled */
static void rat_reduce(Poly *Np, Poly *Dp, Poly *g)
{
    Poly q;
    int64_t cn, cd, gg;
    int i;
    poly_gcd(Np, Dp, g);
    if (g->deg >= 1) {
        if (poly_div_exact(Np, g, &q)) *Np = q;
        if (poly_div_exact(Dp, g, &q)) *Dp = q;
    }
    cn = Np->deg < 0 ? 0 : poly_content(Np); cd = poly_content(Dp);
    gg = gcd64(cn, cd);
    if (gg == 0) gg = 1;
    if (Dp->c[Dp->deg] < 0) gg = -gg;
    for (i = 0; i <= Np->deg; i++) Np->c[i] /= gg;
    for (i = 0; i <= Dp->deg; i++) Dp->c[i] /= gg;
}

static void rat_print(Out *o, const Poly *Np, const Poly *Dp)
{
    Fact f;
    char a[80], b[80];
    int la, lb, i, w;
    if (Np->deg < 0) { MSG(o, "= 0"); return; }
    poly_factor(Np, &f); fact_str(&f, a, sizeof a);
    if (strlen(a) > 36) poly_str(Np, a, sizeof a);
    if (Dp->deg == 0 && Dp->c[0] == 1) { LONG(o, "=", a); return; }
    poly_factor(Dp, &f); fact_str(&f, b, sizeof b);
    if (strlen(b) > 36) poly_str(Dp, b, sizeof b);
    la = (int)strlen(a); lb = (int)strlen(b);
    w = la > lb ? la : lb;
    if (w > 36) w = 36;
    nl(o); S(o, "  "); for (i = 0; i < (w - la) / 2; i++) S(o, " "); S(o, a);
    nl(o); S(o, " "); for (i = 0; i < w + 2; i++) S(o, "-");
    nl(o); S(o, "  "); for (i = 0; i < (w - lb) / 2; i++) S(o, " "); S(o, b);
}

static void excluded(Out *o, const Poly *D1, const Poly *D2, const Poly *D3)
{
    real r[24];
    Fact f;
    int n = 0, i, j, m;
    const Poly *ds[3];
    ds[0] = D1; ds[1] = D2; ds[2] = D3;
    for (i = 0; i < 3; i++) {
        real t[PMAX + 2];
        if (!ds[i]) continue;
        poly_factor(ds[i], &f);
        m = fact_roots(&f, t, PMAX + 2);
        for (j = 0; j < m && n < 24; j++) {
            int k, dup = 0;
            for (k = 0; k < n; k++) if (absr(r[k] - t[j]) < 1e-9L) dup = 1;
            if (!dup) r[n++] = t[j];
        }
    }
    if (n) {
        nl(o); S(o, "x " G_NE "\t");
        for (i = 0; i < n; i++) { if (i) S(o, ", "); Q6(o, r[i]); }
    }
}

static void f_ratsimp(const In *in, Out *o)
{
    Poly Np, Dp, D0, g;
    char t[64];
    if (!get_poly(in, 0, &Np, o) || !get_poly(in, 1, &Dp, o)) return;
    if (Dp.deg < 0) { MSG(o, "The bottom cannot be 0"); return; }
    D0 = Dp;
    rat_reduce(&Np, &Dp, &g);
    rat_print(o, &Np, &Dp);
    if (g.deg >= 1) {
        Fact f;
        poly_factor(&g, &f); fact_str(&f, t, sizeof t);
        LONG(o, "Cancelled", t);
    } else MSG(o, "No common factors to cancel");
    excluded(o, &D0, 0, 0);
}

static void rdiv(const Poly *a, const Poly *b, real *q, int *dq)   /* real quotient */
{
    real r[PMAX + 1];
    int i, k;
    for (i = 0; i <= PMAX; i++) { r[i] = i <= a->deg ? (real)a->c[i] : 0; q[i] = 0; }
    *dq = a->deg - b->deg;
    for (k = a->deg - b->deg; k >= 0; k--) {
        real f = r[k + b->deg] / (real)b->c[b->deg];
        q[k] = f;
        for (i = 0; i <= b->deg; i++) r[k + i] -= f * (real)b->c[i];
    }
}

static void f_asym(const In *in, Out *o)
{
    Poly Np, Dp, g;
    Fact f;
    real r[PMAX + 2], q[PMAX + 1];
    char t[64];
    int n, i, dq, shown = 0;
    if (!get_poly(in, 0, &Np, o) || !get_poly(in, 1, &Dp, o)) return;
    if (Dp.deg < 0) { MSG(o, "The bottom cannot be 0"); return; }
    if (Np.deg < 0) { MSG(o, "The function is just 0"); return; }
    rat_reduce(&Np, &Dp, &g);
    /* holes: roots of the cancelled factor that are no longer zeros of the bottom */
    poly_factor(&g, &f); n = fact_roots(&f, r, PMAX + 2);
    nl(o); S(o, "Holes\t");
    for (i = 0; i < n; i++) {
        real den = poly_eval(&Dp, r[i]);
        if (absr(den) < 1e-9L) continue;
        if (shown) S(o, " ");
        S(o, "("); Q(o, r[i]); S(o, ", "); Q(o, poly_eval(&Np, r[i]) / den); S(o, ")");
        shown = 1;
    }
    if (!shown) S(o, "none");
    poly_factor(&Dp, &f); n = fact_roots(&f, r, PMAX + 2);
    nl(o); S(o, "Vertical\t");
    if (n == 0) S(o, "none");
    for (i = 0; i < n; i++) { if (i) S(o, ", "); S(o, "x = "); Q(o, r[i]); }
    if (Np.deg < Dp.deg) LS(o, "Horizontal", "y = 0");
    else if (Np.deg == Dp.deg) { nl(o); S(o, "Horizontal\ty = "); Q(o, (real)Np.c[Np.deg] / (real)Dp.c[Dp.deg]); }
    else {
        rdiv(&Np, &Dp, q, &dq);
        rpoly_str(q, dq, t, sizeof t);
        nl(o); S(o, dq == 1 ? "Slant\ty = " : "End curve\ty = "); S(o, t);
    }
    poly_factor(&Np, &f); n = fact_roots(&f, r, PMAX + 2);
    LIST(o, "x-intercepts", r, n);
    nl(o); S(o, "y-intercept\t");
    if (Dp.c[0] == 0) S(o, "none"); else Q(o, (real)Np.c[0] / (real)Dp.c[0]);
}

static void rat_op(const In *in, Out *o, int op)   /* 0 add, 1 subtract, 2 multiply, 3 divide */
{
    Poly n1, d1, n2, d2, Np, Dp, a, b, g;
    int i, ok;
    if (!get_poly(in, 0, &n1, o) || !get_poly(in, 1, &d1, o) || !get_poly(in, 2, &n2, o) || !get_poly(in, 3, &d2, o)) return;
    if (d1.deg < 0 || d2.deg < 0 || (op == 3 && n2.deg < 0)) { MSG(o, "Cannot divide by 0"); return; }
    if (op < 2) {
        ok = poly_mul(&n1, &d2, &a) && poly_mul(&n2, &d1, &b) && poly_mul(&d1, &d2, &Dp);
        if (ok) {
            Np = a;
            for (i = 0; i <= PMAX; i++) Np.c[i] = a.c[i] + (op ? -b.c[i] : b.c[i]);
            Np.deg = PMAX;
            poly_norm(&Np);
        }
    } else if (op == 2) ok = poly_mul(&n1, &n2, &Np) && poly_mul(&d1, &d2, &Dp);
    else ok = poly_mul(&n1, &d2, &Np) && poly_mul(&d1, &n2, &Dp);
    if (!ok) { MSG(o, "Too big: the result passes degree 8"); return; }
    rat_reduce(&Np, &Dp, &g);
    rat_print(o, &Np, &Dp);
    excluded(o, &d1, &d2, op == 3 ? &n2 : 0);
}
static void f_ratadd(const In *in, Out *o) { rat_op(in, o, 0); }
static void f_ratsub(const In *in, Out *o) { rat_op(in, o, 1); }
static void f_ratmul(const In *in, Out *o) { rat_op(in, o, 2); }
static void f_ratdiv(const In *in, Out *o) { rat_op(in, o, 3); }

static int one_blank(const In *in, int n, Out *o)
{
    int i, b = -1, c = 0;
    for (i = 0; i < n; i++) if (in->blank[i]) { b = i; c++; }
    if (c != 1) { MSG(o, "Leave exactly one box empty"); return -1; }
    return b;
}

static void f_work(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1], t = in->v[2], x;
    int k = one_blank(in, 3, o);
    if (k < 0) return;
    if (k == 2) { LV(o, "Together", 1 / (1 / a + 1 / b)); return; }
    x = 1 / (1 / t - 1 / (k == 0 ? b : a));
    if (x <= 0 || is_bad(x)) { MSG(o, "Not possible with those times"); return; }
    LV(o, k == 0 ? "Worker A alone" : "Worker B alone", x);
}

static void f_drt(const In *in, Out *o)
{
    int k = one_blank(in, 3, o);
    if (k < 0) return;
    if (k == 0) LV(o, "Distance", in->v[1] * in->v[2]);
    else if (k == 1) LV(o, "Rate", in->v[0] / in->v[2]);
    else LV(o, "Time", in->v[0] / in->v[1]);
}



/* ================= triangles and trig ================= */
static void f_pyth(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1], c = in->v[2], x2;
    int nb = in->blank[0] + in->blank[1] + in->blank[2], k;
    if (nb == 0) {
        real s = a * a + b * b;
        MSG(o, absr(s - c * c) < 1e-9L * (1 + s) ? "Yes: a right triangle" : "No: not a right triangle");
        nl(o); S(o, "a" G_SQ " + b" G_SQ "\t"); N(o, s);
        nl(o); S(o, "c" G_SQ "\t"); N(o, c * c);
        return;
    }
    k = one_blank(in, 3, o);
    if (k < 0) return;
    if (k == 2) x2 = a * a + b * b;
    else {
        real leg = k == 0 ? b : a;
        x2 = c * c - leg * leg;
        if (x2 <= 0) { MSG(o, "c must be the longest side"); return; }
    }
    nl(o); S(o, k == 0 ? "a\t" : k == 1 ? "b\t" : "c\t");
    if (SQRTX(o, x2)) { S(o, " = "); N(o, sqrtl(x2)); }
    else if (!is_int(x2) || x2 > 1e8L) N(o, sqrtl(x2));
    if (k == 0) a = sqrtl(x2); else if (k == 1) b = sqrtl(x2); else c = sqrtl(x2);
    LV(o, "Area", a * b / 2);
    LV(o, "Perimeter", a + b + c);
}

static void f_tri3(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1], c = in->v[2], s, A, B, C, mx, rest;
    if (a <= 0 || b <= 0 || c <= 0 || a + b <= c || a + c <= b || b + c <= a) { MSG(o, "Those sides cannot make a triangle"); return; }
    mx = a > b ? (a > c ? a : c) : (b > c ? b : c);
    rest = a * a + b * b + c * c - mx * mx;
    nl(o); S(o, "Type\t");
    S(o, (a == b && b == c) ? "equilateral" : (a == b || b == c || a == c) ? "isosceles" : "scalene");
    S(o, absr(rest - mx * mx) < 1e-9L * mx * mx ? ", right" : rest > mx * mx ? ", acute" : ", obtuse");
    A = acosl((b * b + c * c - a * a) / (2 * b * c)) * 180 / PI;
    B = acosl((a * a + c * c - b * b) / (2 * a * c)) * 180 / PI;
    C = 180 - A - B;
    LV(o, "Angle A", A); LV(o, "Angle B", B); LV(o, "Angle C", C);
    s = (a + b + c) / 2;
    LV(o, "Area", sqrtl(s * (s - a) * (s - b) * (s - c)));
    LV(o, "Perimeter", a + b + c);
}

static void pi_frac(Out *o, real k)   /* prints k*pi as a fraction of pi when k is rational */
{
    int32_t p, q;
    if (clean(k) == 0) { S(o, "0"); return; }
    if (num_frac(k, &p, &q) && q <= 360) {
        if (p == -1) S(o, "-"); else if (p != 1) I(o, p);
        S(o, G_PI);
        if (q != 1) { S(o, "/"); I(o, q); }
    } else { N(o, k); S(o, G_PI); }
}

static void angle_info(Out *o, real d)
{
    real m = d - 360 * floorl(d / 360), ref;
    ref = m <= 90 ? m : m <= 180 ? 180 - m : m <= 270 ? m - 180 : 360 - m;
    nl(o); S(o, "Coterminal\t"); N(o, m); S(o, G_DEG ", "); N(o, m - 360); S(o, G_DEG);
    nl(o); S(o, "Reference\t"); N(o, ref); S(o, G_DEG);
    nl(o); S(o, "Quadrant\t");
    S(o, (m == 0 || m == 90 || m == 180 || m == 270) ? "on an axis" : m < 90 ? "I" : m < 180 ? "II" : m < 270 ? "III" : "IV");
}

static void f_deg2rad(const In *in, Out *o)
{
    real d = in->v[0];
    LV(o, "Radians", d * PI / 180);
    nl(o); S(o, "In " G_PI "\t"); pi_frac(o, d / 180);
    angle_info(o, d);
}

static void f_rad2deg(const In *in, Out *o)
{
    real d;
    if (in->blank[0] == in->blank[1]) { MSG(o, "Fill in one box, leave the other empty"); return; }
    d = in->blank[0] ? in->v[1] * 180 : in->v[0] * 180 / PI;
    nl(o); S(o, "Degrees\t"); N(o, d); S(o, G_DEG);
    angle_info(o, d);
}

static void f_arc(const In *in, Out *o)
{
    real r = in->v[0], d = in->v[1];
    LV(o, "Arc length", r * d * PI / 180);
    LV(o, "Sector area", r * r * d * PI / 360);
    nl(o); S(o, "In " G_PI "\tarc "); pi_frac(o, r * d / 180); S(o, ", area "); pi_frac(o, r * r * d / 360);
    LV(o, "Circumference", 2 * PI * r);
    LV(o, "Circle area", PI * r * r);
}



/* ================= statistics ================= */
static real sorted[MAXL];
static void sort_list(const real *v, int n)
{
    int i, j;
    for (i = 0; i < n; i++) {
        real x = v[i];
        for (j = i; j > 0 && sorted[j - 1] > x; j--) sorted[j] = sorted[j - 1];
        sorted[j] = x;
    }
}
static real median(const real *s, int n) { return n % 2 ? s[n / 2] : (s[n / 2 - 1] + s[n / 2]) / 2; }

static void f_stats(const In *in, Out *o)
{
    const real *v = in->list[0];
    int n = in->ln[0], i;
    real sum = 0, mean, ss = 0, mad = 0;
    for (i = 0; i < n; i++) sum += v[i];
    mean = sum / n;
    for (i = 0; i < n; i++) { ss += (v[i] - mean) * (v[i] - mean); mad += absr(v[i] - mean); }
    sort_list(v, n);
    nl(o); S(o, "Count, sum\t"); I(o, n); S(o, ", "); N(o, sum);
    LV(o, "Mean", mean);
    LV(o, "Median", median(sorted, n));
    nl(o); S(o, "Min, max\t"); N(o, sorted[0]); S(o, ", "); N(o, sorted[n - 1]);
    LV(o, "Range", sorted[n - 1] - sorted[0]);
    LV(o, "MAD", mad / n);
    if (n > 1) LV(o, "SD (sample)", sqrtl(ss / (n - 1))); else LS(o, "SD (sample)", "needs 2+ values");
    LV(o, "SD (population)", sqrtl(ss / n));
}

static void f_five(const In *in, Out *o)
{
    int n = in->ln[0], h = n / 2;
    real q1, q3, iqr;
    if (n < 2) { MSG(o, "Enter at least 2 values"); return; }
    sort_list(in->list[0], n);
    q1 = median(sorted, h); q3 = median(sorted + (n + 1) / 2, h); iqr = q3 - q1;
    LV(o, "Minimum", sorted[0]);
    LV(o, "Q1", q1);
    LV(o, "Median", median(sorted, n));
    LV(o, "Q3", q3);
    LV(o, "Maximum", sorted[n - 1]);
    LV(o, "IQR", iqr);
    nl(o); S(o, "Outliers if\t< "); N(o, q1 - 1.5L * iqr); S(o, " or > "); N(o, q3 + 1.5L * iqr);
}

static void f_linreg(const In *in, Out *o)
{
    const real *x = in->list[0], *y = in->list[1];
    int n = in->ln[0], i;
    real sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0, m, b, den, r;
    if (n != in->ln[1] || n < 2) { MSG(o, "Both lists need the same count (2+)"); return; }
    for (i = 0; i < n; i++) { sx += x[i]; sy += y[i]; sxx += x[i] * x[i]; syy += y[i] * y[i]; sxy += x[i] * y[i]; }
    den = n * sxx - sx * sx;
    if (den == 0) { MSG(o, "All x values are the same"); return; }
    m = (n * sxy - sx * sy) / den; b = (sy - m * sx) / n;
    LV(o, "Slope", m);
    LV(o, "y-intercept", b);
    LINE(o, "Best fit", m, b);
    den = den * (n * syy - sy * sy);
    if (den > 0) { r = (n * sxy - sx * sy) / sqrtl(den); LV(o, "r", r); LV(o, "r" G_SQ, r * r); }
}



/* ================= numbers and money ================= */
static void f_fraction(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1];
    if (b == 0) { MSG(o, "The bottom cannot be 0"); return; }
    if (is_int(a) && is_int(b)) {
        int64_t p = (int64_t)(a < 0 ? a - 0.5L : a + 0.5L), q = (int64_t)(b < 0 ? b - 0.5L : b + 0.5L), g = gcd64(p, q);
        if (g) { p /= g; q /= g; }
        if (q < 0) { p = -p; q = -q; }
        nl(o); S(o, "Simplified\t"); I(o, p); if (q != 1) { S(o, "/"); I(o, q); }
        if (q != 1 && (p > q || -p > q)) {
            int64_t r = p % q;
            nl(o); S(o, "Mixed\t"); I(o, p / q); S(o, " and "); I(o, r < 0 ? -r : r); S(o, "/"); I(o, q);
        }
    }
    nl(o); S(o, "Decimal\t"); N(o, a / b);
    nl(o); S(o, "Percent\t"); N(o, 100 * a / b); S(o, "%");
}

static void f_dec2frac(const In *in, Out *o)
{
    int32_t p, q;
    real x = in->v[0];
    if (!num_frac2(x, 2000, 2e-8L, &p, &q)) { MSG(o, "No simple fraction found"); return; }
    nl(o); S(o, "Fraction\t"); I(o, p); if (q != 1) { S(o, "/"); I(o, q); }
    if (q != 1 && (p > q || -p > q)) {
        int32_t r = p % q;
        nl(o); S(o, "Mixed\t"); I(o, p / q); S(o, " and "); I(o, r < 0 ? -r : r); S(o, "/"); I(o, q);
    }
    nl(o); S(o, "Percent\t"); N(o, 100 * x); S(o, "%");
}

static void f_gcdlcm(const In *in, Out *o)
{
    int64_t g = 0, l = 1;
    int i, big = 0;
    for (i = 0; i < in->ln[0]; i++) {
        real v = in->list[0][i];
        int64_t k;
        if (!is_int(v) || v == 0) { MSG(o, "Use whole numbers that are not 0"); return; }
        k = (int64_t)(absr(v) + 0.5L);
        g = gcd64(g, k);
        if (!big) { l = l / gcd64(l, k) * k; if (l > 1000000000000000LL) big = 1; }
    }
    nl(o); S(o, "GCF\t"); I(o, g);
    nl(o); S(o, "LCM\t"); if (big) S(o, "too large"); else I(o, l);
}

static void f_primes(const In *in, Out *o)
{
    real v = in->v[0];
    int32_t n, f;
    int cnt = 0, first = 1, e;
    int32_t divisors = 1;
    if (!is_int(v) || v < 2 || v > 2e9L) { MSG(o, "Use a whole number from 2 to 2 billion"); return; }
    n = (int32_t)(v + 0.5L);
    nl(o); S(o, "=\t");
    for (f = 2; f <= n / f; f += (f == 2 ? 1 : 2)) {
        e = 0;
        while (n % f == 0) { n /= f; e++; }
        if (e) {
            if (!first) S(o, " " G_DOT " ");
            I(o, f);
            if (e == 2) S(o, G_SQ); else if (e == 3) S(o, G_CUBE); else if (e > 3) { S(o, "^"); I(o, e); }
            first = 0; cnt += e; divisors *= e + 1;
        }
    }
    if (n > 1) { if (!first) S(o, " " G_DOT " "); I(o, n); cnt++; divisors *= 2; }
    if (cnt == 1) MSG(o, "It is prime");
    nl(o); S(o, "Factors\t"); I(o, divisors); S(o, " in all");
}

static void f_pctchange(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1], p;
    if (a == 0) { MSG(o, "The starting value cannot be 0"); return; }
    p = (b - a) / absr(a) * 100;
    nl(o); S(o, "Change\t"); N(o, p); S(o, p > 0 ? "% increase" : p < 0 ? "% decrease" : "%");
    LV(o, "Difference", b - a);
    LV(o, "Multiplier", b / a);
}

static void f_pctof(const In *in, Out *o)
{
    real p = in->v[0], y = in->v[1];
    LV(o, "Answer", p / 100 * y);
    LV(o, "After increase", y * (1 + p / 100));
    LV(o, "After decrease", y * (1 - p / 100));
}

static void money(Out *o, const char *label, real x)
{
    real r = floorl(absr(x) * 100 + 0.5L) / 100;
    nl(o); S(o, label); S(o, "\t"); N(o, x < 0 ? -r : r);
}

static void f_compound(const In *in, Out *o)
{
    real P = in->v[0], r = in->v[1] / 100, n = in->v[2], t = in->v[3], A;
    if (n <= 0) { MSG(o, "Times per year must be above 0"); return; }
    A = P * powl(1 + r / n, n * t);
    money(o, "Final amount", A);
    money(o, "Interest", A - P);
    money(o, "If continuous", P * expl(r * t));
}

static void f_simple(const In *in, Out *o)
{
    real P = in->v[0], r = in->v[1] / 100, t = in->v[2];
    money(o, "Interest", P * r * t);
    money(o, "Final amount", P + P * r * t);
}

static void f_growtime(const In *in, Out *o)
{
    real P = in->v[0], A = in->v[1], r = in->v[2] / 100, n = in->v[3];
    if (P <= 0 || A <= 0 || r <= 0 || n <= 0) { MSG(o, "All values must be above 0"); return; }
    LV(o, "Years needed", logl(A / P) / (n * logl(1 + r / n)));
    LV(o, "Doubling time", logl(2.0L) / (n * logl(1 + r / n)));
}



#pragma GCC diagnostic pop
