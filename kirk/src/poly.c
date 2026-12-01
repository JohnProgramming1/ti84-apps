/* Integer-coefficient polynomial tools: printing, exact division, GCD, factoring. */
#include "kit.h"
#include <math.h>
#include <string.h>

static void app(char *buf, int max, const char *s)
{
    int n = (int)strlen(buf);
    while (*s && n < max - 1) buf[n++] = *s++;
    buf[n] = 0;
}

int64_t gcd64(int64_t a, int64_t b)
{
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b) { int64_t t = a % b; a = b; b = t; }
    return a;
}

void poly_norm(Poly *p)
{
    while (p->deg >= 0 && p->c[p->deg] == 0) p->deg--;
}

int poly_from_list(const real *v, int n, Poly *p)
{
    int i;
    if (n < 1 || n > PMAX + 1) return 0;
    for (i = 0; i <= PMAX; i++) p->c[i] = 0;
    for (i = 0; i < n; i++) {
        if (!is_int(v[i]) || v[i] > 1e7L || v[i] < -1e7L) return 0;
        p->c[n - 1 - i] = (int64_t)(v[i] < 0 ? v[i] - 0.5L : v[i] + 0.5L);
    }
    p->deg = n - 1;
    poly_norm(p);
    return 1;
}

int64_t poly_content(const Poly *p)
{
    int64_t g = 0;
    int i;
    for (i = 0; i <= p->deg; i++) g = gcd64(g, p->c[i]);
    return g ? g : 1;
}

static void poly_primitive(Poly *p)
{
    int64_t g = poly_content(p);
    int i;
    if (p->deg >= 0 && p->c[p->deg] < 0) g = -g;
    for (i = 0; i <= p->deg; i++) p->c[i] /= g;
}

int poly_mul(const Poly *a, const Poly *b, Poly *r)
{
    int i, j;
    for (i = 0; i <= PMAX; i++) r->c[i] = 0;
    if (a->deg < 0 || b->deg < 0) { r->deg = -1; return 1; }
    if (a->deg + b->deg > PMAX) return 0;
    for (i = 0; i <= a->deg; i++)
        for (j = 0; j <= b->deg; j++) r->c[i + j] += a->c[i] * b->c[j];
    r->deg = a->deg + b->deg;
    return 1;
}

real poly_eval(const Poly *p, real x)
{
    real v = 0;
    int i;
    for (i = p->deg; i >= 0; i--) v = v * x + (real)p->c[i];
    return v;
}

void poly_gcd(const Poly *a, const Poly *b, Poly *g)
{
    Poly A = *a, B = *b, R;
    int i;
    if (A.deg < 0) { *g = B; if (g->deg >= 0) poly_primitive(g); return; }
    if (B.deg < 0) { *g = A; poly_primitive(g); return; }
    poly_primitive(&A); poly_primitive(&B);
    if (A.deg < B.deg) { R = A; A = B; B = R; }
    while (B.deg >= 0) {
        R = A;
        while (R.deg >= B.deg) {
            int k = R.deg - B.deg;
            int64_t lr = R.c[R.deg], lb = B.c[B.deg], gg = gcd64(lr, lb);
            int64_t m1 = lb / gg, m2 = lr / gg;
            for (i = 0; i <= R.deg; i++) R.c[i] *= m1;
            for (i = 0; i <= B.deg; i++) R.c[i + k] -= m2 * B.c[i];
            R.c[R.deg] = 0;
            poly_norm(&R);
            if (R.deg >= 0) poly_primitive(&R);
        }
        A = B; B = R;
    }
    poly_primitive(&A);
    *g = A;
}

int poly_div_exact(const Poly *a, const Poly *g, Poly *q)
{
    Poly R = *a;
    int k, i;
    for (i = 0; i <= PMAX; i++) q->c[i] = 0;
    if (g->deg < 0 || a->deg < g->deg) return 0;
    for (k = a->deg - g->deg; k >= 0; k--) {
        int64_t t = R.c[k + g->deg];
        if (t % g->c[g->deg]) return 0;
        t /= g->c[g->deg];
        q->c[k] = t;
        for (i = 0; i <= g->deg; i++) R.c[i + k] -= t * g->c[i];
    }
    for (i = 0; i <= a->deg; i++)
        if (R.c[i]) return 0;
    q->deg = a->deg - g->deg;
    poly_norm(q);
    return 1;
}

/* divide in place by (q x - p); returns 1 only if it divides exactly */
static int div_lin(Poly *a, int32_t q, int32_t p)
{
    int64_t c[PMAX + 1], t;
    int i, n = a->deg;
    if (n < 1) return 0;
    if (a->c[n] % q) return 0;
    c[n - 1] = a->c[n] / q;
    for (i = n - 1; i >= 1; i--) {
        t = a->c[i] + (int64_t)p * c[i];
        if (t % q) return 0;
        c[i - 1] = t / q;
    }
    if (a->c[0] + (int64_t)p * c[0] != 0) return 0;
    for (i = 0; i < n; i++) a->c[i] = c[i];
    a->c[n] = 0;
    a->deg = n - 1;
    return 1;
}

static void add_lin(Fact *f, int32_t q, int32_t p, int m)
{
    int i;
    for (i = 0; i < f->nlin; i++)
        if (f->q[i] == q && f->p[i] == p) { f->mult[i] = (uint8_t)(f->mult[i] + m); return; }
    if (f->nlin < PMAX) {
        f->q[f->nlin] = q; f->p[f->nlin] = p; f->mult[f->nlin] = (uint8_t)m;
        f->nlin++;
    }
}

static void try_root(Poly *P, Fact *f, int32_t p, int32_t q)
{
    int s;
    if (gcd64(p, q) != 1) return;
    for (s = 0; s < 2; s++) {
        int32_t sp = s ? -p : p;
        int m = 0;
        while (P->deg >= 2 && div_lin(P, q, sp)) m++;
        if (m) add_lin(f, q, sp, m);
    }
}

static void try_p(Poly *P, Fact *f, int32_t p, int32_t l0)
{
    int32_t d;
    for (d = 1; d <= l0 / d; d++)
        if (l0 % d == 0) {
            try_root(P, f, p, d);
            if (d != l0 / d) try_root(P, f, p, l0 / d);
        }
}

/* quartic with no rational roots: try (a x^2 + b x + c)(d x^2 + e x + f) */
static int split_quartic(const Poly *P, Poly *u, Poly *v)
{
    int64_t a4 = P->c[4], a3 = P->c[3], a2 = P->c[2], a1 = P->c[1], a0 = P->c[0];
    int64_t n0 = a0 < 0 ? -a0 : a0, a, cc, b;
    int pass;
    if (a4 > 2000000 || n0 > 2000000 || n0 == 0) return 0;
    for (a = 1; a <= a4 / a; a++) {
        int64_t d = a4 / a;
        if (a4 % a) continue;
        for (cc = 1; cc <= n0 / cc; cc++) {
            if (n0 % cc) continue;
            for (pass = 0; pass < 4; pass++) {
                int64_t c = (pass & 1) ? n0 / cc : cc, f;
                if (pass & 2) c = -c;
                f = a0 / c;
                for (b = -60; b <= 60; b++) {
                    int64_t num = a3 - b * d, e;
                    if (num % a) continue;
                    e = num / a;
                    if (a * f + b * e + c * d == a2 && b * f + c * e == a1) {
                        memset(u, 0, sizeof *u); memset(v, 0, sizeof *v);
                        u->deg = 2; u->c[2] = a; u->c[1] = b; u->c[0] = c;
                        v->deg = 2; v->c[2] = d; v->c[1] = e; v->c[0] = f;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

void poly_factor(const Poly *a, Fact *f)
{
    Poly P = *a;
    int64_t g;
    int i, m = 0;
    f->nlin = 0; f->nrest = 0; f->content = 1;
    if (P.deg < 0) { f->content = 0; return; }
    g = poly_content(&P);
    if (P.c[P.deg] < 0) g = -g;
    f->content = g;
    for (i = 0; i <= P.deg; i++) P.c[i] /= g;
    while (P.deg > 0 && P.c[0] == 0) {
        for (i = 0; i < P.deg; i++) P.c[i] = P.c[i + 1];
        P.c[P.deg] = 0; P.deg--; m++;
    }
    if (m) add_lin(f, 1, 0, m);
    if (P.deg >= 2) {
        int64_t n0 = P.c[0] < 0 ? -P.c[0] : P.c[0], l0 = P.c[P.deg];
        if (n0 <= 2000000000LL && l0 <= 2000000000LL) {
            int32_t d, n = (int32_t)n0, l = (int32_t)l0;
            for (d = 1; d <= n / d && P.deg >= 2; d++)
                if (n % d == 0) {
                    try_p(&P, f, d, l);
                    if (d != n / d) try_p(&P, f, n / d, l);
                }
        }
    }
    if (P.deg == 1) {
        add_lin(f, (int32_t)P.c[1], (int32_t)-P.c[0], 1);
    } else if (P.deg == 4 && split_quartic(&P, &f->rest[0], &f->rest[1])) {
        f->nrest = 2;
    } else if (P.deg >= 2) {
        f->rest[0] = P; f->nrest = 1;
    }
}

void rpoly_str(const real *c, int deg, char *buf, int max)
{
    char t[24];
    int i, first = 1;
    buf[0] = 0;
    for (i = deg; i >= 0; i--) {
        real v = clean(c[i]), a = v < 0 ? -v : v;
        if (v == 0) continue;
        if (first) { if (v < 0) app(buf, max, "-"); }
        else app(buf, max, v < 0 ? " - " : " + ");
        first = 0;
        if (i == 0 || a != 1) {
            num_nice(a, t);
            if (i > 0 && strchr(t, '/')) { app(buf, max, "("); app(buf, max, t); app(buf, max, ")"); }
            else app(buf, max, t);
        }
        if (i >= 1) app(buf, max, "x");
        if (i == 2) app(buf, max, G_SQ);
        else if (i == 3) app(buf, max, G_CUBE);
        else if (i > 3) { t[0] = '^'; put_int(t + 1, i); app(buf, max, t); }
    }
    if (first) app(buf, max, "0");
}

void poly_str(const Poly *p, char *buf, int max)
{
    real c[PMAX + 1];
    int i;
    for (i = 0; i <= PMAX; i++) c[i] = i <= p->deg ? (real)p->c[i] : 0;
    rpoly_str(c, p->deg < 0 ? 0 : p->deg, buf, max);
}

void fact_str(const Fact *f, char *buf, int max)
{
    char t[64];
    int i, pieces = f->nlin + f->nrest;
    buf[0] = 0;
    if (pieces == 0) { put_int(t, f->content); app(buf, max, t); return; }
    if (f->content == -1) app(buf, max, "-");
    else if (f->content != 1) { put_int(t, f->content); app(buf, max, t); }
    for (i = 0; i < f->nlin; i++) {
        if (f->q[i] == 1 && f->p[i] == 0) app(buf, max, "x");
        else {
            char *w = t;
            *w++ = '(';
            if (f->q[i] != 1) w = put_int(w, f->q[i]);
            *w++ = 'x'; *w++ = ' ';
            *w++ = f->p[i] > 0 ? '-' : '+';
            *w++ = ' ';
            w = put_int(w, f->p[i] > 0 ? f->p[i] : -(int64_t)f->p[i]);
            *w++ = ')'; *w = 0;
            app(buf, max, t);
        }
        if (f->mult[i] == 2) app(buf, max, G_SQ);
        else if (f->mult[i] == 3) app(buf, max, G_CUBE);
        else if (f->mult[i] > 3) { t[0] = '^'; put_int(t + 1, f->mult[i]); app(buf, max, t); }
    }
    for (i = 0; i < f->nrest; i++) {
        poly_str(&f->rest[i], t, sizeof t);
        if (pieces == 1 && f->content == 1) app(buf, max, t);
        else { app(buf, max, "("); app(buf, max, t); app(buf, max, ")"); }
    }
}

int fact_roots(const Fact *f, real *roots, int max)
{
    int i, n = 0;
    for (i = 0; i < f->nlin && n < max; i++) roots[n++] = (real)f->p[i] / (real)f->q[i];
    for (i = 0; i < f->nrest; i++) {
        const Poly *r = &f->rest[i];
        if (r->deg == 2) {
            real a = (real)r->c[2], b = (real)r->c[1], c = (real)r->c[0], d = b * b - 4 * a * c;
            if (d >= 0 && n + 1 < max) {
                d = sqrtl(d);
                roots[n++] = (-b - d) / (2 * a);
                roots[n++] = (-b + d) / (2 * a);
            }
        }
    }
    return n;
}
