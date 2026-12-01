/* Chemistry engine: periodic table data (masses from the AP Chemistry exam table),
   formula reading, equation balancing, electron configurations, sig-fig output. */
#include "chem.h"
#include <math.h>
#include <string.h>

const char el_sym[NEL + 1][3] = {
    "",   "H",  "He", "Li", "Be", "B",  "C",  "N",  "O",  "F",  "Ne", "Na", "Mg", "Al", "Si", "P",  "S",
    "Cl", "Ar", "K",  "Ca", "Sc", "Ti", "V",  "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn", "Ga", "Ge", "As",
    "Se", "Br", "Kr", "Rb", "Sr", "Y",  "Zr", "Nb", "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn",
    "Sb", "Te", "I",  "Xe", "Cs", "Ba", "La", "Ce", "Pr", "Nd", "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho",
    "Er", "Tm", "Yb", "Lu", "Hf", "Ta", "W",  "Re", "Os", "Ir", "Pt", "Au", "Hg", "Tl", "Pb", "Bi", "Po",
    "At", "Rn", "Fr", "Ra", "Ac", "Th", "Pa", "U",  "Np", "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm", "Md",
    "No", "Lr", "Rf", "Db", "Sg", "Bh", "Hs", "Mt", "Ds", "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og",
};

const char *const el_name[NEL + 1] = {
    "", "Hydrogen", "Helium", "Lithium", "Beryllium", "Boron", "Carbon", "Nitrogen", "Oxygen", "Fluorine",
    "Neon", "Sodium", "Magnesium", "Aluminum", "Silicon", "Phosphorus", "Sulfur", "Chlorine", "Argon",
    "Potassium", "Calcium", "Scandium", "Titanium", "Vanadium", "Chromium", "Manganese", "Iron", "Cobalt",
    "Nickel", "Copper", "Zinc", "Gallium", "Germanium", "Arsenic", "Selenium", "Bromine", "Krypton",
    "Rubidium", "Strontium", "Yttrium", "Zirconium", "Niobium", "Molybdenum", "Technetium", "Ruthenium",
    "Rhodium", "Palladium", "Silver", "Cadmium", "Indium", "Tin", "Antimony", "Tellurium", "Iodine", "Xenon",
    "Cesium", "Barium", "Lanthanum", "Cerium", "Praseodymium", "Neodymium", "Promethium", "Samarium",
    "Europium", "Gadolinium", "Terbium", "Dysprosium", "Holmium", "Erbium", "Thulium", "Ytterbium",
    "Lutetium", "Hafnium", "Tantalum", "Tungsten", "Rhenium", "Osmium", "Iridium", "Platinum", "Gold",
    "Mercury", "Thallium", "Lead", "Bismuth", "Polonium", "Astatine", "Radon", "Francium", "Radium",
    "Actinium", "Thorium", "Protactinium", "Uranium", "Neptunium", "Plutonium", "Americium", "Curium",
    "Berkelium", "Californium", "Einsteinium", "Fermium", "Mendelevium", "Nobelium", "Lawrencium",
    "Rutherfordium", "Dubnium", "Seaborgium", "Bohrium", "Hassium", "Meitnerium", "Darmstadtium",
    "Roentgenium", "Copernicium", "Nihonium", "Flerovium", "Moscovium", "Livermorium", "Tennessine",
    "Oganesson",
};

/* atomic masses exactly as printed on the AP Chemistry periodic table (0 = none printed) */
static const float mass_tab[NEL + 1] = {
    0,      1.008f,  4.00f,   6.94f,   9.01f,   10.81f,  12.01f,  14.01f,  16.00f,  19.00f,  20.18f,
    22.99f, 24.30f,  26.98f,  28.09f,  30.97f,  32.06f,  35.45f,  39.95f,  39.10f,  40.08f,  44.96f,
    47.87f, 50.94f,  52.00f,  54.94f,  55.85f,  58.93f,  58.69f,  63.55f,  65.38f,  69.72f,  72.63f,
    74.92f, 78.97f,  79.90f,  83.80f,  85.47f,  87.62f,  88.91f,  91.22f,  92.91f,  95.95f,  0,
    101.07f, 102.91f, 106.42f, 107.87f, 112.41f, 114.82f, 118.71f, 121.76f, 127.60f, 126.90f, 131.29f,
    132.91f, 137.33f, 138.91f, 140.12f, 140.91f, 144.24f, 0,       150.36f, 151.97f, 157.25f, 158.93f,
    162.50f, 164.93f, 167.26f, 168.93f, 173.05f, 174.97f, 178.49f, 180.95f, 183.84f, 186.21f, 190.23f,
    192.22f, 195.08f, 196.97f, 200.59f, 204.38f, 207.2f,  208.98f, 0,       0,       0,       0,
    0,      0,       232.04f, 231.04f, 238.03f,
};

/* Pauling electronegativity x 100 (0 = not listed) */
static const uint16_t en_tab[95] = {
    0,   220, 0,   98,  157, 204, 255, 304, 344, 398, 0,   93,  131, 161, 190, 219, 258, 316, 0,
    82,  100, 136, 154, 163, 166, 155, 183, 188, 191, 190, 165, 181, 201, 218, 255, 296, 300,
    82,  95,  122, 133, 160, 216, 190, 220, 228, 220, 193, 169, 178, 196, 205, 210, 266, 260,
    79,  89,  110, 112, 113, 114, 0,   117, 0,   120, 0,   122, 123, 124, 125, 0,   127,
    130, 150, 236, 190, 220, 220, 228, 254, 200, 162, 233, 202, 200, 220, 0,
    70,  90,  110, 130, 150, 138, 136, 128,
};

real el_mass(int z) { return (z >= 1 && z <= NEL && z < (int)(sizeof mass_tab / sizeof mass_tab[0])) ? (real)mass_tab[z] : 0; }
real el_en(int z) { return (z >= 1 && z < 95) ? en_tab[z] / 100.0L : 0; }

int el_find(const char *s, int len)
{
    int z;
    if (len < 1 || len > 2) return 0;
    for (z = 1; z <= NEL; z++)
        if (el_sym[z][0] == s[0] && (len == 1 ? el_sym[z][1] == 0 : (el_sym[z][1] == s[1] && el_sym[z][2] == 0))) return z;
    return 0;
}

int el_pos(int z, int *row, int *col)
{
    if (z < 1 || z > NEL) return 0;
    if (z == 1) { *row = 1; *col = 1; }
    else if (z == 2) { *row = 1; *col = 18; }
    else if (z <= 4) { *row = 2; *col = z - 2; }
    else if (z <= 10) { *row = 2; *col = z + 8; }
    else if (z <= 12) { *row = 3; *col = z - 10; }
    else if (z <= 18) { *row = 3; *col = z; }
    else if (z <= 36) { *row = 4; *col = z - 18; }
    else if (z <= 54) { *row = 5; *col = z - 36; }
    else if (z <= 56) { *row = 6; *col = z - 54; }
    else if (z <= 71) { *row = 8; *col = z - 54; }
    else if (z <= 86) { *row = 6; *col = z - 68; }
    else if (z <= 88) { *row = 7; *col = z - 86; }
    else if (z <= 103) { *row = 9; *col = z - 86; }
    else { *row = 7; *col = z - 100; }
    return 1;
}

const char *const el_kind_name[10] = {
    "alkali metal", "alkaline earth metal", "transition metal", "post-transition metal", "metalloid",
    "nonmetal", "halogen", "noble gas", "lanthanide", "actinide",
};

int el_kind(int z)
{
    static const uint8_t metalloid[] = {5, 14, 32, 33, 51, 52};
    static const uint8_t nonmetal[] = {1, 6, 7, 8, 15, 16, 34};
    static const uint8_t halogen[] = {9, 17, 35, 53, 85, 117};
    static const uint8_t noble[] = {2, 10, 18, 36, 54, 86, 118};
    int row, col, i;
    for (i = 0; i < 6; i++) if (metalloid[i] == z) return 4;
    for (i = 0; i < 7; i++) if (nonmetal[i] == z) return 5;
    for (i = 0; i < 6; i++) if (halogen[i] == z) return 6;
    for (i = 0; i < 7; i++) if (noble[i] == z) return 7;
    el_pos(z, &row, &col);
    if (row == 8) return 8;
    if (row == 9) return 9;
    if (col == 1) return 0;
    if (col == 2) return 1;
    if (col <= 12) return 2;
    return 3;
}

/* ---------------- formulas ---------------- */
char chem_errsym[4];

const char *chem_errmsg(int e)
{
    switch (e) {
        case 1: return "Type a formula";
        case 2: return "Not an element:";
        case 3: return "Start symbols with a capital";
        case 4: return "Check the parentheses";
        case 5: return "Too many different elements";
        case 6: return "Too many nested parentheses";
        case 7: return "A number there is too big";
        case 8: return "Can't read a character";
        case 9: return "A count can't be 0";
        case 10: return "Use [sto" G_ARROW "] for the arrow";
        case 11: return "Too many substances (max 8)";
        case 12: return "A formula is too long";
        case 13: return "Something on each side";
        case 20: return "Can't balance: check formulas";
        case 21: return "More than one way to balance";
        default: return "Can't read that";
    }
}

static int add_el(Comp *f, int z, long c)
{
    int i;
    for (i = 0; i < f->n; i++)
        if (f->z[i] == z) { c += f->c[i]; if (c > 30000) return 7; f->c[i] = (int16_t)c; return 0; }
    if (f->n >= MAXE) return 5;
    if (c > 30000) return 7;
    f->z[f->n] = (uint8_t)z; f->c[f->n] = (int16_t)c; f->n++;
    return 0;
}

static const char *read_count(const char *s, const char *end, long *n)
{
    long v = 0;
    int any = 0;
    while (s < end && *s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); if (v > 30000) v = 30001; s++; any = 1; }
    *n = any ? v : 1;
    return s;
}

static int parse_seq(const char *s, const char *end, long mult, Comp *f, int depth)
{
    if (depth > 4) return 6;
    while (s < end) {
        char c = *s;
        if (c == ' ') { s++; continue; }
        if (c >= 'A' && c <= 'Z') {
            int z = 0, len = 1, e;
            long n;
            if (s + 1 < end && s[1] >= 'a' && s[1] <= 'z') { len = 2; z = el_find(s, 2); }
            else z = el_find(s, 1);
            if (!z) { chem_errsym[0] = s[0]; chem_errsym[1] = len == 2 ? s[1] : 0; chem_errsym[2] = 0; return 2; }
            s = read_count(s + len, end, &n);
            if (n == 0 || mult == 0) return 9;
            if ((e = add_el(f, z, n * mult)) != 0) return e;
        } else if (c == '(' || c == '[') {
            const char *q = s + 1;
            int lvl = 1, e;
            long n;
            char close = c == '(' ? ')' : ']';
            while (q < end && lvl) { if (*q == c) lvl++; else if (*q == close) lvl--; if (lvl) q++; }
            if (q >= end) return 4;
            read_count(q + 1, end, &n);
            if (n == 0) return 9;
            if (mult * n > 30000) return 7;
            if ((e = parse_seq(s + 1, q, mult * n, f, depth + 1)) != 0) return e;
            s = read_count(q + 1, end, &n);
        } else if (c >= 'a' && c <= 'z') return 3;
        else if (c == ')' || c == ']') return 4;
        else return 8;
    }
    return 0;
}

int chem_parse(const char *s, int len, Comp *f)
{
    const char *end = s + len, *part = s;
    f->n = 0;
    while (s < end && *s == ' ') s++;
    if (s >= end) return 1;
    part = s;
    for (;;) {
        const char *q = part;
        long coef;
        int e;
        while (q < end && *q != '*' && *q != C_DOT) q++;
        part = read_count(part, q, &coef);      /* the 5 in CuSO4*5H2O */
        if ((e = parse_seq(part, q, coef, f, 0)) != 0) return e;
        if (q >= end) break;
        part = q + 1;
    }
    return f->n ? 0 : 1;
}

real comp_mass(const Comp *f, int *missing)
{
    real m = 0;
    int i;
    *missing = 0;
    for (i = 0; i < f->n; i++) {
        real a = el_mass(f->z[i]);
        if (a == 0) { *missing = f->z[i]; return 0; }
        m += a * f->c[i];
    }
    return m;
}

/* ---------------- equations ---------------- */
static int is_arrow(char c) { return c == '>' || c == '=' || c == C_ARROWCH; }

int eqn_parse(const char *s, Eqn *e)
{
    const char *p = s, *start;
    int side = 0, lvl = 0, k, err;
    e->ns = 0; e->nreact = 0;
    for (k = 0; s[k]; k++) if (is_arrow(s[k])) break;
    if (!s[k]) return 10;
    start = p;
    for (;; p++) {
        if (*p == '(' || *p == '[') lvl++;
        else if (*p == ')' || *p == ']') lvl--;
        if (!*p || (lvl == 0 && (*p == '+' || is_arrow(*p)))) {
            const char *a = start, *b = p;
            char *d;
            while (a < b && *a == ' ') a++;
            while (b > a && b[-1] == ' ') b--;
            while (a < b && *a >= '0' && *a <= '9') a++;     /* a typed coefficient is ignored */
            while (a < b && *a == ' ') a++;
            if (a == b) return 13;
            if (e->ns >= MAXS) return 11;
            if (b - a > 22) return 12;
            d = e->sp[e->ns];
            while (a < b) { if (*a != ' ') *d++ = *a; a++; }
            *d = 0;
            if ((err = chem_parse(e->sp[e->ns], (int)strlen(e->sp[e->ns]), &e->f[e->ns])) != 0) return err;
            e->ns++;
            if (*p && is_arrow(*p)) {
                if (side) return 10;
                side = 1; e->nreact = e->ns;
                while (p[1] == '>' || p[1] == '=') p++;    /* "->" or "=>" */
            }
            if (!*p) break;
            start = p + 1;
        }
    }
    if (!side || e->nreact == 0 || e->nreact == e->ns) return 13;
    return 0;
}

static long gcdl(long a, long b) { while (b) { long t = a % b; a = b; b = t; } return a < 0 ? -a : a; }

int eqn_balance(Eqn *e)
{
    static real m[MAXE * 2][MAXS], x[MAXS];   /* static: the CE stack is small */
    real mn;
    static uint8_t els[MAXE * 2];
    int ne = 0, ns = e->ns, r, c, i, j, rank = 0, piv[MAXE * 2], freec = -1;
    long k, g;
    for (i = 0; i < ns; i++)
        for (j = 0; j < e->f[i].n; j++) {
            int z = e->f[i].z[j], t;
            for (t = 0; t < ne; t++) if (els[t] == z) break;
            if (t == ne) { if (ne >= MAXE * 2) return 20; els[ne++] = (uint8_t)z; }
        }
    for (r = 0; r < ne; r++)
        for (c = 0; c < ns; c++) {
            m[r][c] = 0;
            for (j = 0; j < e->f[c].n; j++) if (e->f[c].z[j] == els[r]) m[r][c] = e->f[c].c[j];
            if (c >= e->nreact) m[r][c] = -m[r][c];
        }
    /* reduced row echelon form */
    for (c = 0; c < ns && rank < ne; c++) {
        int best = rank;
        for (r = rank + 1; r < ne; r++) if (fabsl(m[r][c]) > fabsl(m[best][c])) best = r;
        if (fabsl(m[best][c]) < 1e-9L) continue;
        for (j = 0; j < ns; j++) { real t = m[rank][j]; m[rank][j] = m[best][j]; m[best][j] = t; }
        for (j = ns - 1; j >= 0; j--) m[rank][j] /= m[rank][c];
        for (r = 0; r < ne; r++)
            if (r != rank && fabsl(m[r][c]) > 1e-12L) {
                real f = m[r][c];
                for (j = 0; j < ns; j++) m[r][j] -= f * m[rank][j];
            }
        piv[rank++] = c;
    }
    if (ns - rank != 1) return ns - rank == 0 ? 20 : 21;
    for (c = 0; c < ns; c++) {
        for (r = 0; r < rank; r++) if (piv[r] == c) break;
        if (r == rank) { freec = c; break; }
    }
    for (c = 0; c < ns; c++) x[c] = 0;
    x[freec] = 1;
    for (r = 0; r < rank; r++) x[piv[r]] = -m[r][freec];
    mn = 0;
    for (c = 0; c < ns; c++) {
        if (x[c] <= 1e-9L) return 20;
        if (mn == 0 || x[c] < mn) mn = x[c];
    }
    for (c = 0; c < ns; c++) x[c] /= mn;
    for (k = 1; k <= 2000; k++) {
        for (c = 0; c < ns; c++) {
            real v = x[c] * k;
            if (fabsl(v - roundl(v)) > 1e-6L * (1 + v)) break;
        }
        if (c == ns) break;
    }
    if (k > 2000) return 20;
    g = 0;
    for (c = 0; c < ns; c++) { e->coef[c] = (long)roundl(x[c] * k); g = gcdl(g, e->coef[c]); }
    if (g > 1) for (c = 0; c < ns; c++) e->coef[c] /= g;
    return 0;
}

int eqn_find(const Eqn *e, const char *s)
{
    char t[24], *d = t;
    int i, n = 0;
    Comp f;
    while (*s == ' ' || (*s >= '0' && *s <= '9')) s++;
    while (*s && n < 22) { if (*s != ' ') { *d++ = *s; n++; } s++; }
    *d = 0;
    for (i = 0; i < e->ns; i++) if (!strcmp(t, e->sp[i])) return i;
    if (chem_parse(t, (int)strlen(t), &f)) return -1;
    for (i = 0; i < e->ns; i++) {              /* same atoms written differently */
        int a, b, same = f.n == e->f[i].n;
        for (a = 0; same && a < f.n; a++) {
            for (b = 0; b < e->f[i].n; b++) if (e->f[i].z[b] == f.z[a]) break;
            if (b == e->f[i].n || e->f[i].c[b] != f.c[a]) same = 0;
        }
        if (same) return i;
    }
    return -1;
}

void eqn_str(const Eqn *e, char *buf, int max)
{
    int i, n = 0;
    buf[0] = 0;
    for (i = 0; i < e->ns; i++) {
        char t[40], *p = t;
        if (i) { const char *sep = i == e->nreact ? " " G_ARROW " " : " + "; strcpy(p, sep); p += strlen(sep); }
        if (e->coef[i] != 1) p = put_int(p, e->coef[i]);
        strcpy(p, e->sp[i]);
        if (n + (int)strlen(t) >= max) return;
        strcpy(buf + n, t);
        n += (int)strlen(t);
    }
}

/* ---------------- electron configurations ---------------- */
const char *const orb_name[NORB] = {
    "1s", "2s", "2p", "3s", "3p", "4s", "3d", "4p", "5s", "4d", "5p", "6s", "4f", "5d", "6p", "7s", "5f", "6d", "7p",
};
static const uint8_t orb_cap[NORB] = {2, 2, 6, 2, 6, 2, 10, 6, 2, 10, 6, 2, 14, 10, 6, 2, 14, 10, 6};
static const uint8_t orb_n[NORB] = {1, 2, 2, 3, 3, 4, 3, 4, 5, 4, 5, 6, 4, 5, 6, 7, 5, 6, 7};
static const uint8_t orb_l[NORB] = {0, 0, 1, 0, 1, 0, 2, 1, 0, 2, 1, 0, 3, 2, 1, 0, 3, 2, 1};
/* real ground states that break the filling order: Z, from orbital, to orbital, electrons moved */
static const uint8_t exc[][4] = {
    {24, 5, 6, 1}, {29, 5, 6, 1}, {41, 8, 9, 1}, {42, 8, 9, 1}, {44, 8, 9, 1}, {45, 8, 9, 1}, {46, 8, 9, 2},
    {47, 8, 9, 1}, {57, 12, 13, 1}, {58, 12, 13, 1}, {64, 12, 13, 1}, {78, 11, 13, 1}, {79, 11, 13, 1},
    {89, 16, 17, 1}, {90, 16, 17, 2}, {91, 16, 17, 1}, {92, 16, 17, 1}, {93, 16, 17, 1}, {96, 16, 17, 1},
};

void econfig(int z, int charge, uint8_t *occ)
{
    int i, e = charge < 0 ? z - charge : z;
    for (i = 0; i < NORB; i++) { int t = e > orb_cap[i] ? orb_cap[i] : e; occ[i] = (uint8_t)(t < 0 ? 0 : t); e -= occ[i]; }
    if (charge == 0)
        for (i = 0; i < (int)(sizeof exc / sizeof exc[0]); i++)
            if (exc[i][0] == z) { occ[exc[i][1]] -= exc[i][3]; occ[exc[i][2]] += exc[i][3]; }
    if (charge > 0) {
        for (i = 0; i < (int)(sizeof exc / sizeof exc[0]); i++)
            if (exc[i][0] == z) { occ[exc[i][1]] -= exc[i][3]; occ[exc[i][2]] += exc[i][3]; }
        for (e = 0; e < charge; e++) {          /* cations lose electrons from the highest n first */
            int best = -1;
            for (i = 0; i < NORB; i++)
                if (occ[i] && (best < 0 || orb_n[i] > orb_n[best] || (orb_n[i] == orb_n[best] && orb_l[i] > orb_l[best]))) best = i;
            if (best < 0) break;
            occ[best]--;
        }
    }
}

void econfig_str(int z, int charge, int shorthand, char *buf, int max)
{
    static const uint8_t ngz[] = {2, 10, 18, 36, 54, 86};
    static const uint8_t ngo[] = {1, 3, 5, 8, 11, 15};
    uint8_t occ[NORB];
    int i, start = 0, n = 0, core = -1;
    econfig(z, charge, occ);
    buf[0] = 0;
    if (shorthand) {
        int ne = 0;
        for (i = 0; i < NORB; i++) ne += occ[i];
        /* atoms use the noble gas before them; ions may sit exactly on one (Cl- = [Ar]) */
        for (i = 5; i >= 0; i--) if (charge ? ngz[i] <= ne : ngz[i] < z) { core = i; break; }
        if (core >= 0) {
            int full = 1;
            for (i = 0; i < ngo[core]; i++) if (occ[i] != orb_cap[i]) full = 0;
            if (full) {
                const char *s = el_sym[ngz[core]];
                buf[n++] = '['; buf[n++] = s[0]; if (s[1]) buf[n++] = s[1]; buf[n++] = ']'; buf[n] = 0;
                start = ngo[core];
            }
        }
    }
    for (i = start; i < NORB; i++) {
        char t[8], *p = t;
        if (!occ[i]) continue;
        if (n && buf[n - 1] != ']') *p++ = ' ';
        *p++ = orb_name[i][0]; *p++ = orb_name[i][1];
        p = put_int(p, occ[i]);
        if (n + (p - t) >= max) break;
        memcpy(buf + n, t, (size_t)(p - t)); n += (int)(p - t); buf[n] = 0;
    }
    if (!n) strcpy(buf, "(no electrons)");
}

/* ---------------- sig-fig output ---------------- */
int kit_sig = 4;

void sig_fmtn(real x, int sig, char *buf)
{
    char d[12], *p = buf;
    long long D, lim;
    int e, i, nd;
    if (is_bad(x)) { strcpy(buf, "undefined"); return; }
    if (x == 0) { strcpy(buf, "0"); return; }
    if (sig < 1) sig = 1;
    if (sig > 9) sig = 9;
    if (x < 0) { *p++ = '-'; x = -x; }
    e = (int)floorl(log10l(x));
    for (lim = 1, i = 0; i < sig; i++) lim *= 10;
    D = (long long)roundl(x / powl(10, e - sig + 1));
    if (D >= lim) { D /= 10; e++; }
    if (D < lim / 10) { D *= 10; e--; }
    for (i = sig - 1; i >= 0; i--) { d[i] = (char)('0' + D % 10); D /= 10; }
    d[sig] = 0;
    nd = sig;
    if (e < -3 || e >= 6) {                                   /* scientific: 1.8E-5 */
        while (nd > 1 && d[nd - 1] == '0') nd--;
        *p++ = d[0];
        if (nd > 1) { *p++ = '.'; for (i = 1; i < nd; i++) *p++ = d[i]; }
        *p++ = 'E';
        p = put_int(p, e);
        *p = 0;
        return;
    }
    if (e < 0) {
        *p++ = '0'; *p++ = '.';
        for (i = -1; i > e; i--) *p++ = '0';
        while (nd > 1 && d[nd - 1] == '0') nd--;
        for (i = 0; i < nd; i++) *p++ = d[i];
    } else {
        for (i = 0; i <= e; i++) *p++ = i < sig ? d[i] : '0';
        if (e + 1 < sig) {
            int last = sig;
            while (last > e + 1 && d[last - 1] == '0') last--;
            if (last > e + 1) { *p++ = '.'; for (i = e + 1; i < last; i++) *p++ = d[i]; }
        }
    }
    *p = 0;
}

void sig_fmt(real x, char *buf) { sig_fmtn(x, kit_sig, buf); }
