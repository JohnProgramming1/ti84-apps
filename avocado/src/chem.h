#ifndef CHEM_H
#define CHEM_H
#include "kit.h"

#define NEL 118
extern const char el_sym[NEL + 1][3];
extern const char *const el_name[NEL + 1];
real el_mass(int z);                 /* AP table mass, 0 when the table gives none */
real el_en(int z);                   /* Pauling electronegativity, 0 when unknown */
int el_find(const char *s, int len); /* symbol -> Z, 0 if not an element */
int el_pos(int z, int *row, int *col);   /* periodic table cell: row 1-7, f rows 8-9; col 1-18 */
int el_kind(int z);                  /* 0 alkali .. 9 actinide, see el_kind_name */
extern const char *const el_kind_name[10];

/* formulas: "Ca(NO3)2", "CuSO4*5H2O" */
#define MAXE 12
typedef struct {
    uint8_t n;               /* distinct elements, in the order they first appear */
    uint8_t z[MAXE];
    int16_t c[MAXE];
} Comp;
int chem_parse(const char *s, int len, Comp *f);   /* 0 ok, else an error code */
const char *chem_errmsg(int e);
extern char chem_errsym[4];                         /* the unknown symbol, for messages */
real comp_mass(const Comp *f, int *missing_z);      /* 0 and *missing_z when an element has no mass */

/* equations: "C3H8 + O2 > CO2 + H2O" ('>' '=' or the arrow glyph) */
#define MAXS 8
typedef struct {
    uint8_t ns, nreact;
    char sp[MAXS][24];       /* each species without spaces or a typed coefficient */
    Comp f[MAXS];
    long coef[MAXS];         /* balanced coefficients */
} Eqn;
int eqn_parse(const char *s, Eqn *e);    /* 0 ok, else an error code (chem_errmsg) */
int eqn_balance(Eqn *e);                 /* 0 ok */
int eqn_find(const Eqn *e, const char *formula);   /* species index or -1 */
void eqn_str(const Eqn *e, char *buf, int max);    /* "C3H8 + 5O2 \x8e 3CO2 + 4H2O" */

/* electron configurations */
#define NORB 19
extern const char *const orb_name[NORB];   /* "1s" "2s" "2p" ... in filling order */
void econfig(int z, int charge, uint8_t *occ);    /* occupancy per orbital (filling order) */
void econfig_str(int z, int charge, int shorthand, char *buf, int max);

/* numbers with the chosen significant figures: 0.0123, 1.80E-5, 12300 */
void sig_fmt(real x, char *buf);
void sig_fmtn(real x, int sig, char *buf);
#endif
