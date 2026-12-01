/* Recursive-descent expression evaluator:
   numbers, x, + - * / ^, parentheses, sqrt glyph, implied multiplication (2x, 3(x+1)). */
#include "kit.h"
#include <math.h>

static const char *p;
static real xval;
static int err, allowx, depth;

static real e_expr(void);
static real e_unary(void);

static real nan_(void) { volatile real z = 0; return z / z; }

static real ipow(real b, real e)
{
    if (is_int(e) && e < 1025 && e > -1025) {
        long n = (long)(e < 0 ? -e : e);
        real r = 1, m = b;
        while (n) { if (n & 1) r *= m; m *= m; n >>= 1; }
        return e < 0 ? 1 / r : r;
    }
    if (b < 0) return nan_();
    if (b == 0) return e > 0 ? 0 : nan_();
    return powl(b, e);
}

static int starts_primary(char c)
{
    return (c >= '0' && c <= '9') || c == '.' || c == '(' || c == C_SQRT || (allowx && c == 'x');
}

static real e_primary(void)
{
    char c = *p;
    real v;
    if ((c >= '0' && c <= '9') || c == '.') {
        real scale = 1;
        int digits = 0;
        v = 0;
        while (*p >= '0' && *p <= '9') { v = v * 10 + (*p - '0'); p++; digits++; }
        if (*p == '.') {
            p++;
            while (*p >= '0' && *p <= '9') { scale /= 10; v += (*p - '0') * scale; p++; digits++; }
        }
        if (!digits) err = 1;
        return v;
    }
    if (c == 'x' && allowx) { p++; return xval; }
    if (c == '(') {
        if (++depth > 24) { err = 1; return 0; }
        p++;
        v = e_expr();
        depth--;
        if (*p == ')') p++;
        else if (*p) err = 1;          /* a missing ")" at the very end is fine, like on the calculator */
        return v;
    }
    if (c == C_SQRT) {
        if (++depth > 24) { err = 1; return 0; }
        p++;
        v = e_primary();
        depth--;
        return v < 0 ? nan_() : sqrtl(v);
    }
    err = 1;
    return 0;
}

static real e_power(void)
{
    real b = e_primary();
    if (*p == '^') {
        real e;
        p++;
        if (++depth > 24) { err = 1; return 0; }
        e = e_unary();
        depth--;
        return ipow(b, e);
    }
    return b;
}

static real e_unary(void)
{
    if (*p == '-') {
        real v;
        p++;
        if (++depth > 24) { err = 1; return 0; }
        v = -e_unary();
        depth--;
        return v;
    }
    return e_power();
}

static real e_term(void)
{
    real v = e_unary();
    while (!err) {
        if (*p == '*') { p++; v *= e_unary(); }
        else if (*p == '/') { p++; v /= e_unary(); }
        else if (starts_primary(*p)) v *= e_power();
        else break;
    }
    return v;
}

static real e_expr(void)
{
    real v = e_term();
    while (!err) {
        if (*p == '+') { p++; v += e_term(); }
        else if (*p == '-') { p++; v -= e_term(); }
        else break;
    }
    return v;
}

int expr_eval(const char *s, real x, int allow_x, real *out)
{
    p = s; xval = x; allowx = allow_x; err = 0; depth = 0;
    if (!*s) return 0;
    *out = e_expr();
    if (*p) err = 1;
    return !err;
}
