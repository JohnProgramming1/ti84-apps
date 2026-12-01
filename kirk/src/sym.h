/* KIRK symbolic engine: expressions as trees in a fixed node pool. */
#ifndef SYM_H
#define SYM_H
#include "kit.h"

enum { N_NUM, N_X, N_Y, N_PI, N_E, N_ADD, N_SUB, N_MUL, N_DIV, N_POW, N_NEG, N_FN };
enum { F_SIN, F_COS, F_TAN, F_SEC, F_CSC, F_COT, F_LN, F_LOG, F_SQRT, F_ASIN, F_ACOS, F_ATAN, F_ABS };
#define V_X 1   /* x allowed */
#define V_Y 2   /* y allowed */
#define V_T 4   /* t allowed (it is the same variable as x) */

typedef struct { real v; int16_t a, b; uint8_t op, fn; } Node;

extern int serr;       /* set when the pool runs out */
extern char sym_var;   /* letter printed for the main variable: 'x' or 't' */

void sym_reset(void);
int sym_mark(void);
void sym_release(int m);
int sym_parse(const char *s, int vars);      /* node, or -1 if it does not parse */
real sym_eval(int n, real x, real y);        /* radians */
int sym_has(int n, int var);                 /* var = N_X or N_Y */
int sym_num(real v);
int sym_mk(int op, int a, int b);
int sym_fn(int f, int a);
int sym_diff(int n, int var);                /* raw derivative: simplify it after */
int sym_simp(int n);
int sym_subst(int n, int repl);              /* replace x with repl */
int sym_integ(int n);                        /* antiderivative (checked), or -1 */
int sym_poly(int n, real *c);                /* coefficients c[0..12], degree or -1 */
void sym_print(int n, char *buf, int max);
#endif
