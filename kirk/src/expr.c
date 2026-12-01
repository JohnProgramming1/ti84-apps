/* Number boxes and old tools evaluate through the symbolic parser (radians). */
#include "kit.h"
#include "sym.h"
#include <math.h>

static real nan_(void) { volatile real z = 0; return z / z; }

/* b^e, exact for whole exponents; odd roots of negatives work: (-8)^(1/3) = -2 */
real kit_pow(real b, real e)
{
    if (is_int(e) && e < 1025 && e > -1025) {
        long n = (long)(fabsl(e) + 0.5L);
        real r = 1, m = b;
        while (n) { if (n & 1) r *= m; m *= m; n >>= 1; }
        return e < 0 ? 1 / r : r;
    }
    if (b < 0) {
        int32_t p, q;
        if (num_frac2(e, 99, 1e-12L, &p, &q) && (q % 2)) {
            real r = powl(-b, e);
            return (p % 2) ? -r : r;
        }
        return nan_();
    }
    if (b == 0) return e > 0 ? 0 : nan_();
    return powl(b, e);
}

int expr_eval(const char *s, real x, int allow_x, real *out)
{
    int m = sym_mark(), n, ok, se = serr;
    serr = 0;
    n = sym_parse(s, allow_x ? V_X : 0);
    ok = n >= 0 && !serr;
    if (ok) *out = sym_eval(n, x, 0);
    sym_release(m);
    serr = se;
    return ok;
}

int expr_ok(const char *s, int vars)
{
    int m = sym_mark(), n, ok, se = serr;
    serr = 0;
    n = sym_parse(s, vars);
    ok = n >= 0 && !serr;
    sym_release(m);
    serr = se;
    return ok;
}
