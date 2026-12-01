#ifndef KIT_H
#define KIT_H
#include <stdint.h>

typedef long double real;

/* ---- platform layer (calc: main.c, PC test build: native/host.c) ---- */
#ifdef KIT_HOST
extern uint16_t host_fb[320 * 240];
#define FB host_fb
#else
#define FB ((uint16_t *)0xD40000) /* LCD memory, 320x240, 16 bits per pixel */
#endif
int plat_key(void); /* blocks; returns a K_ code or an ASCII char */

enum { K_UP = 1, K_DOWN, K_LEFT, K_RIGHT, K_ENTER, K_CLEAR, K_DEL, K_QUIT, K_NEG, K_SQRT, K_SQUARE, K_SIN, K_COS, K_TAN,
       K_ASIN, K_ACOS, K_ATAN, K_LN, K_LOG, K_EXP, K_TENX, K_PI, K_E, K_RECIP, K_VIEW,
       K_PLUS = '+', K_MINUS = '-' };

/* extra glyphs in the font (octal escapes so they are safe inside strings) */
#define G_SQRT  "\200"
#define G_PI    "\201"
#define G_SQ    "\202"
#define G_CUBE  "\203"
#define G_PM    "\204"
#define G_DEG   "\205"
#define G_THETA "\206"
#define G_NE    "\207"
#define G_LE    "\210"
#define G_GE    "\211"
#define G_INF   "\212"
#define G_APX   "\213"
#define G_DOT   "\214"
#define G_SIGMA "\215"
#define G_ARROW "\216"
#define G_SUBN  "\217"
#define G_SUBK  "\220"
#define G_SUB0  "\221"
#define G_SUBM  "\222"
#define G_SUB1  "\223"
#define G_SUB2  "\224"
#define G_MU    "\225"
#define G_DELTA "\226"
#define G_INT   "\227"
#define C_SQRT  ((char)0200)
#define C_PI    ((char)0201)
#define NGLYPH  (95 + 24)
extern const unsigned char font8x16[NGLYPH][16];

/* ---- reference pages ---- */
typedef struct {
    const char *title;
    const char *text;
    uint16_t nlines;
} Doc;
extern const Doc docs[];
extern const unsigned char doc_count;

/* ---- numbers (num.c) ---- */
int is_bad(real x);
real clean(real x);                              /* snaps float fuzz near 0 to 0 */
void num_fmt(real x, int sig, char *buf);        /* sig significant digits (2..10) */
void num_format(real x, char *buf);              /* 10 significant digits, <= 17 chars */
int num_frac(real x, int32_t *p, int32_t *q);    /* 1 if x = p/q with a small q */
int num_frac2(real x, int32_t maxq, real rtol, int32_t *p, int32_t *q);
void num_nice(real x, char *buf);                /* "7/3" when rational, else decimal */
char *put_int(char *p, int64_t v);
int is_int(real x);
void simplify_root(int32_t n, int k, int32_t *out, int32_t *in); /* n = out^k * in */

/* ---- expressions (expr.c) ---- */
int expr_eval(const char *s, real x, int allow_x, real *out);   /* 0 = syntax error */
int expr_ok(const char *s, int vars);                          /* parses with these variables? */
real kit_pow(real b, real e);                                  /* exact for whole exponents */

/* ---- polynomials (poly.c) ---- */
#define PMAX 8
typedef struct { int deg; int64_t c[PMAX + 1]; } Poly;   /* c[i] = coefficient of x^i, deg -1 = zero */
typedef struct {
    int64_t content;
    int nlin;
    int32_t q[PMAX], p[PMAX];     /* linear factors (q x - p) */
    uint8_t mult[PMAX];
    int nrest;
    Poly rest[2];                 /* leftover factors that have no rational roots */
} Fact;
int poly_from_list(const real *v, int n, Poly *p);   /* list is highest power first */
void poly_norm(Poly *p);
int64_t gcd64(int64_t a, int64_t b);
int64_t poly_content(const Poly *p);
int poly_mul(const Poly *a, const Poly *b, Poly *r);
void poly_gcd(const Poly *a, const Poly *b, Poly *g);
int poly_div_exact(const Poly *a, const Poly *g, Poly *q);
real poly_eval(const Poly *p, real x);
void poly_factor(const Poly *a, Fact *f);
void fact_str(const Fact *f, char *buf, int max);
void poly_str(const Poly *p, char *buf, int max);
void rpoly_str(const real *c, int deg, char *buf, int max);   /* c[i] = coefficient of x^i */
int fact_roots(const Fact *f, real *roots, int max);          /* real roots, returns count */

/* ---- calculators (calcs.c) ---- */
#define MAXF 6
#define MAXL 48
#define OUTL 30
enum { T_NUM, T_LIST, T_EXPR, T_CALC, T_EXPRY, T_EXPRT };  /* T_CALC: wide, no x. EXPRY: x and y. EXPRT: in t */
enum { F_BLANKOK = 1, F_ONENTER = 2, F_GRAPH = 4 };
typedef struct {
    real v[MAXF];
    uint8_t blank[MAXF];
    const char *txt[MAXF];
    const real *list[MAXF];
    uint8_t ln[MAXF];
} In;
typedef struct {
    char line[OUTL][44];      /* '\t' = label, value in the value column; '\v' = value right after the label */
    uint8_t n, pos;
} Out;
typedef struct {
    const char *name;
    const char *formula;
    const char *hint;
    uint8_t nin, flags;
    const char *in[MAXF];
    const char *def[MAXF];
    uint8_t type[MAXF];
    void (*fn)(const In *in, Out *o);
} Calc;
typedef struct {
    const char *name;
    const Calc *calcs;
    uint8_t n;
} Category;
extern const Category categories[];
#define NCAT 7
extern const Calc calculator_calc;

/* saved settings (theme): platform layer */
#define NSET 4                         /* background, accent, highlight, decimals */
int plat_load(unsigned char *set);     /* 1 if settings were found */
void plat_save(const unsigned char *set);
extern int kit_dig;                    /* significant digits in answers, from Settings */

void app_run(void);
#endif
