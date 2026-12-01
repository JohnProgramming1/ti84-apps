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
        for (i = 0; i < n; i++) { if (i) S(o, ", "); Q(o, r[i]); }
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

#define LL {T_LIST, T_LIST, T_LIST, T_LIST}
static const Calc rational[] = {
    {"Simplify", "Cancels common factors", "x" G_SQ "-4 over x" G_SQ "-5x+6: 1,0,-4 and 1,-5,6", 2, 0,
     {"Top", "Bottom"}, {0}, {T_LIST, T_LIST}, f_ratsimp},
    {"Asymptotes and holes", "Coefficients, highest power first", 0, 2, 0,
     {"Top", "Bottom"}, {0}, {T_LIST, T_LIST}, f_asym},
    {"Add two fractions", "top1/bottom1 + top2/bottom2", "Coefficients, highest power first", 4, 0,
     {"Top 1", "Bottom 1", "Top 2", "Bottom 2"}, {0}, LL, f_ratadd},
    {"Subtract two fractions", "top1/bottom1 - top2/bottom2", "Coefficients, highest power first", 4, 0,
     {"Top 1", "Bottom 1", "Top 2", "Bottom 2"}, {0}, LL, f_ratsub},
    {"Multiply two fractions", "top1/bottom1 " G_DOT " top2/bottom2", "Coefficients, highest power first", 4, 0,
     {"Top 1", "Bottom 1", "Top 2", "Bottom 2"}, {0}, LL, f_ratmul},
    {"Divide two fractions", "(top1/bottom1) / (top2/bottom2)", "Coefficients, highest power first", 4, 0,
     {"Top 1", "Bottom 1", "Top 2", "Bottom 2"}, {0}, LL, f_ratdiv},
    {"Work problem", "1/A + 1/B = 1/together", "Leave the unknown box empty", 3, F_BLANKOK,
     {"Time for A alone", "Time for B alone", "Time together"}, {0}, {T_NUM, T_NUM, T_NUM}, f_work},
    {"Distance = rate x time", "d = r t", "Leave the unknown box empty", 3, F_BLANKOK,
     {"Distance", "Rate", "Time"}, {0}, {T_NUM, T_NUM, T_NUM}, f_drt},
};

/* ================= triangles and trig ================= */
const short uc_deg[16] = {0, 30, 45, 60, 90, 120, 135, 150, 180, 210, 225, 240, 270, 300, 315, 330};
const char *const uc_rad[16] = {
    "0", G_PI "/6", G_PI "/4", G_PI "/3", G_PI "/2", "2" G_PI "/3", "3" G_PI "/4", "5" G_PI "/6",
    G_PI, "7" G_PI "/6", "5" G_PI "/4", "4" G_PI "/3", "3" G_PI "/2", "5" G_PI "/3", "7" G_PI "/4", "11" G_PI "/6"};

int uc_index(int deg)
{
    int i;
    deg %= 360;
    if (deg < 0) deg += 360;
    for (i = 0; i < 16; i++) if (uc_deg[i] == deg) return i;
    return -1;
}

void uc_exact(int idx, int fn, char *buf)
{
    static const char *const tab[6][5] = {
        {"0", "1/2", G_SQRT "2/2", G_SQRT "3/2", "1"},
        {"1", G_SQRT "3/2", G_SQRT "2/2", "1/2", "0"},
        {"0", G_SQRT "3/3", "1", G_SQRT "3", "undefined"},
        {"undefined", "2", G_SQRT "2", "2" G_SQRT "3/3", "1"},
        {"1", "2" G_SQRT "3/3", G_SQRT "2", "2", "undefined"},
        {"undefined", G_SQRT "3", "1", G_SQRT "3/3", "0"}};
    int d = uc_deg[idx], ref = d % 180, r, neg, sneg, cneg;
    const char *m;
    if (ref > 90) ref = 180 - ref;
    r = ref == 0 ? 0 : ref == 30 ? 1 : ref == 45 ? 2 : ref == 60 ? 3 : 4;
    sneg = d > 180; cneg = d > 90 && d < 270;
    neg = (fn == 0 || fn == 3) ? sneg : (fn == 1 || fn == 4) ? cneg : (sneg != cneg);
    m = tab[fn][r];
    if (m[0] == '0' || m[0] == 'u') neg = 0;
    if (neg) *buf++ = '-';
    strcpy(buf, m);
}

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

static void f_trig(const In *in, Out *o)
{
    static const char *const nm[6] = {"sin", "cos", "tan", "csc", "sec", "cot"};
    real d = in->v[0], r = d * PI / 180, s = clean(sinl(r)), c = clean(cosl(r)), v[6];
    char t[24];
    int i, idx = -1;
    if (absr(s) < 1e-11L) s = 0;
    if (absr(c) < 1e-11L) c = 0;
    if (is_int(d) && absr(d) < 1e6L) idx = uc_index((int)(d < 0 ? d - 0.5L : d + 0.5L));
    v[0] = s; v[1] = c; v[2] = s / c; v[3] = 1 / s; v[4] = 1 / c; v[5] = c / s;
    for (i = 0; i < 6; i++) {
        nl(o); S(o, nm[i]); S(o, "\t");
        if ((i == 2 || i == 4) ? c == 0 : (i == 3 || i == 5) ? s == 0 : 0) { S(o, "undefined"); continue; }
        N(o, v[i]);
        if (idx >= 0) { uc_exact(idx, i, t); if (strchr(t, '/') || strchr(t, C_SQRT)) { S(o, " = "); S(o, t); } }
    }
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

static const Calc trig[] = {
    {"Unit circle", 0, 0, 0, F_UNITCIRCLE, {0}, {0}, {0}, 0},
    {"Pythagorean theorem", "a" G_SQ " + b" G_SQ " = c" G_SQ, "Leave the unknown side empty", 3, F_BLANKOK,
     {"Leg a", "Leg b", "Hypotenuse c"}, {0}, {T_NUM, T_NUM, T_NUM}, f_pyth},
    {"Triangle from 3 sides", "Type, angles, area (Heron)", "Angle A is across from side a", 3, 0,
     {"Side a", "Side b", "Side c"}, {0}, {T_NUM, T_NUM, T_NUM}, f_tri3},
    {"Trig values", "All six functions of an angle", "Exact values at unit-circle angles", 1, 0,
     {"Angle (degrees)"}, {0}, {T_NUM}, f_trig},
    {"Degrees to radians", "radians = degrees " G_DOT " " G_PI " / 180", 0, 1, 0,
     {"Degrees"}, {0}, {T_NUM}, f_deg2rad},
    {"Radians to degrees", "degrees = radians " G_DOT " 180 / " G_PI, "For 2" G_PI "/3 type 2/3 in the second box", 2, F_BLANKOK,
     {"Radians (decimal)", "or multiple of " G_PI}, {0}, {T_NUM, T_NUM}, f_rad2deg},
    {"Arc length and sector", "s = r" G_THETA ",  A = r" G_SQ G_THETA "/2  (" G_THETA " in radians)", 0, 2, 0,
     {"Radius", "Angle (degrees)"}, {0}, {T_NUM, T_NUM}, f_arc},
};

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

static const Calc stats[] = {
    {"One-variable statistics", "Type the data with commas", "Mean, median, MAD, standard deviation", 1, 0,
     {"Data"}, {0}, {T_LIST}, f_stats},
    {"Five-number summary", "Min, Q1, median, Q3, max", "Box plot numbers, IQR, outlier limits", 1, 0,
     {"Data"}, {0}, {T_LIST}, f_five},
    {"Line of best fit", "Linear regression  y = mx + b", "Same number of x and y values", 2, 0,
     {"x values", "y values"}, {0}, {T_LIST, T_LIST}, f_linreg},
};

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

static const Calc numbers[] = {
    {"Fraction tools", "Simplify, mixed number, decimal, %", 0, 2, 0,
     {"Top", "Bottom"}, {0}, {T_NUM, T_NUM}, f_fraction},
    {"Decimal to fraction", "Finds the simplest fraction", "Repeating decimals: type 8+ digits", 1, 0,
     {"Decimal"}, {0}, {T_NUM}, f_dec2frac},
    {"GCF and LCM", "Type the numbers with commas", 0, 1, 0,
     {"Numbers"}, {0}, {T_LIST}, f_gcdlcm},
    {"Prime factorization", "Breaks a number into primes", 0, 1, 0,
     {"Number"}, {0}, {T_NUM}, f_primes},
    {"Percent change", "(new - old) / old " G_DOT " 100", 0, 2, 0,
     {"Old value", "New value"}, {0}, {T_NUM, T_NUM}, f_pctchange},
    {"Percent of a number", "p% of y = p/100 " G_DOT " y", 0, 2, 0,
     {"Percent p", "Number y"}, {0}, {T_NUM, T_NUM}, f_pctof},
    {"Compound interest", "A = P(1 + r/n)^(nt)", "n = 12 is monthly, 1 is yearly", 4, 0,
     {"Start amount P", "Rate (% per year)", "Times per year n", "Years t"}, {0, 0, "12", 0},
     {T_NUM, T_NUM, T_NUM, T_NUM}, f_compound},
    {"Simple interest", "I = P r t", 0, 3, 0,
     {"Start amount P", "Rate (% per year)", "Years t"}, {0}, {T_NUM, T_NUM, T_NUM}, f_simple},
    {"Time to reach a goal", "t = ln(A/P) / (n ln(1 + r/n))", 0, 4, 0,
     {"Start amount P", "Goal amount A", "Rate (% per year)", "Times per year n"}, {0, 0, 0, "12"},
     {T_NUM, T_NUM, T_NUM, T_NUM}, f_growtime},
};
