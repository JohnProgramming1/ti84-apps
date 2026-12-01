/* AVOCADO tools, grouped by the AP Chemistry units. Constants are the ones on the
   AP Chemistry Equations and Constants sheet (effective 2025). */
#include "chem.h"

#define AVO 6.022e23L
#define PLANCK 6.626e-34L
#define LIGHT 2.998e8L
#define RGAS 8.314L          /* J / (mol K) */
#define RATM 0.08206L        /* L atm / (mol K) */
#define FARADAY 96485.0L
#define KW 1.0e-14L

/* ---------------- shared helpers ---------------- */
static void SFV(Out *o, real x) { char t[24]; sig_fmt(x, t); S(o, t); }
static void VAL(Out *o, const char *label, real x, const char *unit)
{
    nl(o); S(o, label); S(o, "\t"); SFV(o, x);
    if (unit && *unit) { S(o, " "); S(o, unit); }
}
static int need(const In *in, int n, Out *o)
{
    int i;
    for (i = 0; i < n; i++) if (in->blank[i]) { MSG(o, "Fill in the boxes above"); return 0; }
    return 1;
}
/* exactly one of boxes [from, to] blank: returns its index */
static int one_blank(const In *in, int from, int to, Out *o)
{
    int i, b = -1, c = 0;
    for (i = from; i <= to; i++) if (in->blank[i]) { c++; b = i; }
    if (c != 1) { MSG(o, c ? "Leave only the one to find blank" : "Leave the box to find blank"); return -1; }
    return b;
}
/* any one of boxes [from, to] filled: returns the first filled one */
static int one_filled(const In *in, int from, int to, Out *o)
{
    int i;
    for (i = from; i <= to; i++) if (!in->blank[i]) return i;
    MSG(o, "Fill in one of the boxes");
    return -1;
}
static int bad(real x, Out *o)
{
    if (is_bad(x)) { MSG(o, "No answer: check the numbers"); return 1; }
    return 0;
}
static int formula(const In *in, int i, Comp *f, Out *o)
{
    int e = chem_parse(in->txt[i], (int)strlen(in->txt[i]), f);
    if (e) { nl(o); S(o, chem_errmsg(e)); if (e == 2) { S(o, " "); S(o, chem_errsym); } return 0; }
    return 1;
}
static int fmass(const In *in, int i, Comp *f, real *m, Out *o)
{
    int miss;
    if (!formula(in, i, f, o)) return 0;
    *m = comp_mass(f, &miss);
    if (miss) { nl(o); S(o, el_sym[miss]); S(o, " has no mass on the AP table"); return 0; }
    return 1;
}
/* one element: "Fe" or "26" */
static int element(const In *in, int i, Out *o)
{
    const char *s = in->txt[i];
    int z = 0, n = (int)strlen(s);
    while (n && s[n - 1] == ' ') n--;
    while (*s == ' ') { s++; n--; }
    if (n > 0 && s[0] >= '0' && s[0] <= '9') {
        while (n-- > 0 && *s >= '0' && *s <= '9') { if (z < 1000) z = z * 10 + (*s - '0'); s++; }
        if (z < 1 || z > NEL) z = 0;
    } else if (n == 1 || n == 2) {
        char t[2] = {(char)(s[0] >= 'a' && s[0] <= 'z' ? s[0] - 32 : s[0]), 0};
        if (n == 2) t[1] = (char)(s[1] >= 'A' && s[1] <= 'Z' ? s[1] + 32 : s[1]);
        z = el_find(t, n);
    }
    if (!z) { MSG(o, n ? "Type one element, like Fe or 26" : "Type an element"); return 0; }
    return z;
}
static int count_of(const Comp *f, int z)
{
    int i;
    for (i = 0; i < f->n; i++) if (f->z[i] == z) return f->c[i];
    return 0;
}
static int toint(real x) { return is_bad(x) ? 0 : x > 1e6L ? 1000000 : x < -1e6L ? -1000000 : (int)roundl(x); }
static int is_metal(int z) { int k = el_kind(z); return k <= 3 || k >= 8; }
static real list_sum(const real *v, int n) { real s = 0; int i; for (i = 0; i < n; i++) s += v[i]; return s; }

/* ================= Unit 1: atoms and moles ================= */
static void f_molar(const In *in, Out *o)
{
    Comp f;
    real m;
    int i;
    if (!fmass(in, 0, &f, &m, o)) return;
    VAL(o, "Molar mass", m, "g/mol");
    for (i = 0; i < f.n; i++) {
        char t[24];
        real part = el_mass(f.z[i]) * f.c[i];
        nl(o); S(o, el_sym[f.z[i]]); S(o, el_sym[f.z[i]][1] ? " " : "  ");
        I(o, f.c[i]); S(o, " x "); sig_fmtn(el_mass(f.z[i]), 6, t); S(o, t);
        S(o, " = "); sig_fmtn(part, 6, t); S(o, t);
        S(o, "  "); sig_fmtn(100 * part / m, kit_sig, t); S(o, t); S(o, "%");
    }
}

static void f_gmp(const In *in, Out *o)
{
    Comp f;
    real m, mol = 0;
    int b, i, atoms = 0;
    if (!fmass(in, 0, &f, &m, o)) return;
    if ((b = one_filled(in, 1, 3, o)) < 0) return;
    if (!in->blank[1]) mol = in->v[1] / m;
    else if (!in->blank[2]) mol = in->v[2];
    else mol = in->v[3] / AVO;
    for (i = 0; i < f.n; i++) atoms += f.c[i];
    VAL(o, "Molar mass", m, "g/mol");
    VAL(o, "Grams", mol * m, "g");
    VAL(o, "Moles", mol, "mol");
    VAL(o, "Particles", mol * AVO, "");
    VAL(o, "Atoms", mol * AVO * atoms, "");
    nl(o); nl(o); S(o, "moles = grams / molar mass");
    nl(o); S(o, "particles = moles x 6.022E23");
}

static void f_avgmass(const In *in, Out *o)
{
    int n = in->ln[0], i;
    real tot, avg = 0;
    if (!n || in->ln[1] != n) { MSG(o, "Same number of masses and abundances"); return; }
    tot = list_sum(in->list[1], n);
    for (i = 0; i < n; i++) avg += in->list[0][i] * in->list[1][i];
    if (tot <= 0) { MSG(o, "Abundances must add up to more than 0"); return; }
    avg /= tot;
    VAL(o, "Average mass", avg, "amu");
    nl(o); S(o, tot > 1.5L ? "abundances read as percents" : "abundances read as fractions");
    if (tot > 1.5L ? (tot < 99.5L || tot > 100.5L) : (tot < 0.995L || tot > 1.005L)) { nl(o); S(o, "(they don't add to 100%: scaled)"); }
    nl(o); S(o, "avg = sum of (mass x fraction)");
}

/* symbols typed with or without spaces: "C H O" or "CHO" */
static int symbols(const char *s, uint8_t *z, int max, Out *o)
{
    int n = 0;
    while (*s) {
        int len = 1, e;
        if (*s == ' ' || *s == ',') { s++; continue; }
        if (*s < 'A' || *s > 'Z') { MSG(o, "Element symbols start with a capital"); return 0; }
        if (s[1] >= 'a' && s[1] <= 'z') len = 2;
        e = el_find(s, len);
        if (!e) { nl(o); S(o, "Not an element: "); { char t[3] = {s[0], len == 2 ? s[1] : 0, 0}; S(o, t); } return 0; }
        if (n >= max) { MSG(o, "Too many elements"); return 0; }
        z[n++] = (uint8_t)e;
        s += len;
    }
    if (!n) MSG(o, "Type the elements, like C H O");
    return n;
}

static void f_empirical(const In *in, Out *o)
{
    uint8_t z[8];
    real mol[8], mn = 0, emass = 0;
    int n, i, k, mult = 1;
    long cnt[8];
    char buf[40];
    if ((n = symbols(in->txt[0], z, 8, o)) == 0) return;
    if (in->ln[1] != n) { MSG(o, "One amount for each element"); return; }
    for (i = 0; i < n; i++) {
        if (el_mass(z[i]) == 0) { nl(o); S(o, el_sym[z[i]]); S(o, " has no mass on the AP table"); return; }
        mol[i] = in->list[1][i] / el_mass(z[i]);
        if (mol[i] <= 0) { MSG(o, "Amounts must be more than 0"); return; }
        if (mn == 0 || mol[i] < mn) mn = mol[i];
    }
    for (k = 1; k <= 8; k++) {
        for (i = 0; i < n; i++) { real r = mol[i] / mn * k; if (fabsl(r - roundl(r)) > 0.1L) break; }
        if (i == n) break;
    }
    if (k > 8) k = 1;
    buf[0] = 0;
    for (i = 0; i < n; i++) {
        char t[8];
        cnt[i] = (long)roundl(mol[i] / mn * k);
        nl(o); S(o, el_sym[z[i]]); S(o, "\v "); SFV(o, mol[i]); S(o, " mol  ratio "); SFV(o, mol[i] / mn);
        strcat(buf, el_sym[z[i]]);
        if (cnt[i] != 1) { put_int(t, cnt[i]); strcat(buf, t); }
        emass += cnt[i] * el_mass(z[i]);
    }
    if (k > 1) { nl(o); S(o, "ratios x "); I(o, k); S(o, " to make whole numbers"); }
    LS(o, "Empirical", buf);
    VAL(o, "Empirical mass", emass, "g/mol");
    if (!in->blank[2] && in->v[2] > 0) {
        real r = in->v[2] / emass;
        mult = (int)roundl(r);
        if (mult < 1 || fabsl(r - mult) > 0.1L) { nl(o); S(o, "Molar mass / empirical = "); SFV(o, r); S(o, "?"); return; }
        buf[0] = 0;
        for (i = 0; i < n; i++) {
            char t[8];
            strcat(buf, el_sym[z[i]]);
            if (cnt[i] * mult != 1) { put_int(t, cnt[i] * mult); strcat(buf, t); }
        }
        nl(o); S(o, "Multiply by"); S(o, "\t"); I(o, mult);
        LS(o, "Molecular", buf);
    }
}

static void f_elmass(const In *in, Out *o)
{
    Comp f;
    real m, frac;
    int z, c;
    if (!fmass(in, 0, &f, &m, o)) return;
    if ((z = element(in, 2, o)) == 0) return;
    if ((c = count_of(&f, z)) == 0) { nl(o); S(o, el_sym[z]); S(o, " is not in that formula"); return; }
    frac = c * el_mass(z) / m;
    VAL(o, "Mass percent", 100 * frac, "%");
    if (in->blank[1]) return;
    VAL(o, "Grams of element", in->v[1] * frac, "g");
    VAL(o, "Moles of element", in->v[1] / m * c, "mol");
}

static int unpaired(const uint8_t *occ)
{
    static const uint8_t cap[NORB] = {2, 2, 6, 2, 6, 2, 10, 6, 2, 10, 6, 2, 14, 10, 6, 2, 14, 10, 6};
    int i, u = 0;
    for (i = 0; i < NORB; i++) { int orbs = cap[i] / 2, e = occ[i]; u += e <= orbs ? e : 2 * orbs - e; }
    return u;
}

static void f_econfig(const In *in, Out *o)
{
    int z, q = 0, row, col, i, nmax = 0, val = 0;
    uint8_t occ[NORB];
    char buf[96];
    if ((z = element(in, 0, o)) == 0) return;
    if (!in->blank[1]) q = toint(in->v[1]);
    if (q >= z) { MSG(o, "That charge removes every electron"); return; }
    nl(o); S(o, el_name[z]); S(o, ", Z = "); I(o, z);
    if (q) { S(o, ", ion "); S(o, el_sym[z]); if (q > 1 || q < -1) I(o, q > 0 ? q : -q); S(o, q > 0 ? "+" : "-"); }
    econfig_str(z, q, 1, buf, sizeof buf);
    LONG(o, "Short:", buf);
    econfig_str(z, q, 0, buf, sizeof buf);
    LONG(o, "Full:", buf);
    econfig(z, q, occ);
    for (i = 0; i < NORB; i++) if (occ[i] && orb_name[i][0] - '0' > nmax) nmax = orb_name[i][0] - '0';
    for (i = 0; i < NORB; i++) if (orb_name[i][0] - '0' == nmax && (orb_name[i][1] == 's' || orb_name[i][1] == 'p')) val += occ[i];
    if (el_kind(z) == 2 || el_kind(z) >= 8) {
        int d = 0;
        for (i = 0; i < NORB; i++) if (orb_name[i][1] == 'd' && occ[i]) d = occ[i];
        nl(o); S(o, "d electrons\t"); I(o, d);
    } else { nl(o); S(o, "Valence e-\t"); I(o, val); S(o, "  (n = "); I(o, nmax); S(o, ")"); }
    nl(o); S(o, "Unpaired e-\t"); I(o, unpaired(occ));
    S(o, unpaired(occ) ? "  paramagnetic" : "  diamagnetic");
    el_pos(z, &row, &col);
    nl(o); S(o, "Period "); I(o, row > 7 ? row - 2 : row);
    if (row <= 7) { S(o, ", group "); I(o, col); }
    S(o, ", "); S(o, el_kind_name[el_kind(z)]);
}

static void f_trends(const In *in, Out *o)
{
    int a, b, ra, ca, rb, cb;
    const char *bigger = 0;
    if ((a = element(in, 0, o)) == 0 || (b = element(in, 1, o)) == 0) return;
    if (a == b) { MSG(o, "Pick two different elements"); return; }
    el_pos(a, &ra, &ca); el_pos(b, &rb, &cb);
    if (ra > 7) { ra -= 2; } if (rb > 7) { rb -= 2; }
    if (ra == rb) {
        int right = ca > cb ? a : b;
        bigger = el_sym[right == a ? b : a];
        nl(o); S(o, "Same period (row "); I(o, ra); S(o, ")");
        nl(o); S(o, "Bigger radius\t"); S(o, bigger);
        nl(o); S(o, "Higher IE, EN\t"); S(o, el_sym[right]);
        nl(o); S(o, "Why: same shell, more protons");
        nl(o); S(o, "  (higher Zeff, same shielding)");
    } else if (ca == cb) {
        int lower = ra > rb ? a : b;
        nl(o); S(o, "Same group (column "); I(o, ca); S(o, ")");
        nl(o); S(o, "Bigger radius\t"); S(o, el_sym[lower]);
        nl(o); S(o, "Higher IE, EN\t"); S(o, el_sym[lower == a ? b : a]);
        nl(o); S(o, "Why: more shells, valence e-");
        nl(o); S(o, "  farther from the nucleus");
    } else {
        nl(o); S(o, "Different row and column:");
        nl(o); S(o, "up and right = smaller, higher IE");
        if ((ra < rb && ca > cb) || (rb < ra && cb > ca)) {
            int ur = (ra < rb) ? a : b;
            nl(o); S(o, "Bigger radius\t"); S(o, el_sym[ur == a ? b : a]);
            nl(o); S(o, "Higher IE, EN\t"); S(o, el_sym[ur]);
        } else { nl(o); S(o, "Trend alone can't decide; use data"); }
    }
    if (el_en(a) > 0 && el_en(b) > 0) {
        char t[12];
        nl(o); S(o, "EN: "); S(o, el_sym[a]); S(o, " "); sig_fmtn(el_en(a), 3, t); S(o, t);
        S(o, ", "); S(o, el_sym[b]); S(o, " "); sig_fmtn(el_en(b), 3, t); S(o, t);
    }
}

/* ================= Unit 2: bonding and shapes ================= */
static void f_bondtype(const In *in, Out *o)
{
    int a, b;
    real d;
    if ((a = element(in, 0, o)) == 0 || (b = element(in, 1, o)) == 0) return;
    if (el_en(a) == 0 || el_en(b) == 0) { MSG(o, "No electronegativity for that one"); return; }
    d = fabsl(el_en(a) - el_en(b));
    VAL(o, "EN difference", d, "");
    if (is_metal(a) && is_metal(b)) { MSG(o, "Two metals: metallic bonding"); return; }
    if (is_metal(a) != is_metal(b)) {
        nl(o); S(o, "Metal + nonmetal: ionic");
    } else if (d < 0.4L) { nl(o); S(o, "Nonpolar covalent (diff < 0.4)"); }
    else if (d < 1.8L) { nl(o); S(o, "Polar covalent"); }
    else { nl(o); S(o, "Very polar (ionic character)"); }
    if (d >= 0.4L) {
        int neg = el_en(a) > el_en(b) ? a : b;
        nl(o); S(o, G_DSML "- on "); S(o, el_sym[neg]); S(o, ", " G_DSML "+ on "); S(o, el_sym[neg == a ? b : a]);
    }
    nl(o); S(o, "AP: metal + nonmetal = ionic;");
    nl(o); S(o, "    use EN difference for polarity");
}

static int valence_e(int z)
{
    int row, col;
    el_pos(z, &row, &col);
    if (row > 7) return 3;
    if (z == 2) return 2;
    if (col <= 2) return col;
    if (col >= 13) return col - 10;
    return col;             /* transition metals: s + d */
}

static void f_valence(const In *in, Out *o)
{
    Comp f;
    int i, tot = 0, q = in->blank[1] ? 0 : toint(in->v[1]);
    if (!formula(in, 0, &f, o)) return;
    for (i = 0; i < f.n; i++) {
        int v = valence_e(f.z[i]);
        nl(o); S(o, el_sym[f.z[i]]); S(o, "\v  "); I(o, f.c[i]); S(o, " x "); I(o, v); S(o, " = "); I(o, f.c[i] * v);
        tot += f.c[i] * v;
    }
    if (q) { nl(o); S(o, "charge\v  "); S(o, q < 0 ? "add " : "remove "); I(o, q < 0 ? -q : q); }
    tot -= q;
    nl(o); S(o, "Total valence e-\t"); I(o, tot);
    nl(o); S(o, "Pairs\t"); I(o, tot / 2); if (tot % 2) S(o, " (odd: a radical)");
}

static void f_vsepr(const In *in, Out *o)
{
    static const char *const shape[7][4] = {
        {0, 0, 0, 0}, {0, 0, 0, 0},
        {"linear", 0, 0, 0},
        {"trigonal planar", "bent", 0, 0},
        {"tetrahedral", "trigonal pyramidal", "bent", 0},
        {"trigonal bipyramidal", "seesaw", "T-shaped", "linear"},
        {"octahedral", "square pyramidal", "square planar", 0},
    };
    static const char *const angle[7] = {0, 0, "180", "120", "109.5", "90, 120", "90"};
    static const char *const hyb[7] = {0, 0, "sp", "sp2", "sp3", "sp3d", "sp3d2"};
    Comp f;
    int i, central = -1, outer = 0, outer_need = 0, tot = 0, q = in->blank[1] ? 0 : toint(in->v[1]);
    int lp, dom, same = 1, first_outer = 0, polar;
    if (!formula(in, 0, &f, o)) return;
    for (i = 0; i < f.n; i++) if (f.c[i] == 1 && f.z[i] != 1) { central = i; break; }
    if (central < 0) for (i = 0; i < f.n; i++) if (f.z[i] != 1) { central = i; break; }
    if (central < 0 || f.c[central] != 1) { MSG(o, "Needs one central atom, like SF4"); return; }
    for (i = 0; i < f.n; i++) {
        tot += f.c[i] * valence_e(f.z[i]);
        if (i == central) continue;
        outer += f.c[i];
        outer_need += f.c[i] * (f.z[i] == 1 ? 0 : 6);
        if (!first_outer) first_outer = f.z[i]; else if (f.z[i] != first_outer) same = 0;
    }
    tot -= q;
    lp = (tot - 2 * outer - outer_need);
    if (outer < 1 || outer > 6 || lp < 0 || lp % 2) { MSG(o, "Can't place the electrons; try a"); MSG(o, "single-central-atom formula"); return; }
    lp /= 2;
    dom = outer + lp;
    if (dom < 2 || dom > 6 || lp > 3 || !shape[dom][lp]) { MSG(o, "Shape not covered here"); return; }
    nl(o); S(o, "Central atom\t"); S(o, el_sym[f.z[central]]);
    nl(o); S(o, "Valence e-\t"); I(o, tot);
    nl(o); S(o, "Bonded atoms\t"); I(o, outer);
    nl(o); S(o, "Lone pairs\t"); I(o, lp); S(o, " on "); S(o, el_sym[f.z[central]]);
    nl(o); S(o, "Electron domains\t"); I(o, dom);
    LS(o, "e- geometry", shape[dom][0]);
    LS(o, "Shape", shape[dom][lp]);
    nl(o); S(o, "Bond angle\t"); S(o, angle[dom]); S(o, G_DEG);
    if (lp && dom >= 3 && dom <= 4) S(o, " (a bit less)");
    LS(o, "Hybridization", hyb[dom]);
    /* symmetric shapes with identical outer atoms are nonpolar */
    polar = !same || !(lp == 0 || (dom == 5 && lp == 3) || (dom == 6 && lp == 2));
    LS(o, "Polarity", polar ? "polar" : "nonpolar");
    nl(o); S(o, "(central atom: the one listed once)");
}

static void f_formal(const In *in, Out *o)
{
    real fc;
    if (!need(in, 3, o)) return;
    fc = in->v[0] - in->v[1] - in->v[2];
    nl(o); S(o, "Formal charge\t"); I(o, toint(fc));
    nl(o); S(o, "FC = valence - lone e- - bonds");
    nl(o); S(o, "Best structure: FCs near 0,");
    nl(o); S(o, "negative FC on the most EN atom");
}

/* ================= Unit 3: gases, solutions, light ================= */
static void f_ideal(const In *in, Out *o)
{
    real P = in->v[0], V = in->v[1], n = in->v[2], T = in->v[3];
    int b = one_blank(in, 0, 3, o);
    if (b < 0) return;
    if (b == 0) P = n * RATM * T / V;
    if (b == 1) V = n * RATM * T / P;
    if (b == 2) n = P * V / (RATM * T);
    if (b == 3) T = P * V / (n * RATM);
    if (bad(b == 0 ? P : b == 1 ? V : b == 2 ? n : T, o)) return;
    VAL(o, "P", P, "atm");
    VAL(o, "V", V, "L");
    VAL(o, "n", n, "mol");
    VAL(o, "T", T, "K");
    nl(o); S(o, "R = 0.08206 L atm/(mol K)");
    nl(o); S(o, "T must be in K (" G_DEG "C + 273.15)");
}

static void f_combined(const In *in, Out *o)
{
    real v[6];
    int b = one_blank(in, 0, 5, o), i;
    static const char *const lab[6] = {"P1", "V1", "T1", "P2", "V2", "T2"};
    if (b < 0) return;
    for (i = 0; i < 6; i++) v[i] = in->v[i];
    /* P1 V1 / T1 = P2 V2 / T2 */
    switch (b) {
        case 0: v[0] = v[3] * v[4] / v[5] * v[2] / v[1]; break;
        case 1: v[1] = v[3] * v[4] / v[5] * v[2] / v[0]; break;
        case 2: v[2] = v[0] * v[1] * v[5] / (v[3] * v[4]); break;
        case 3: v[3] = v[0] * v[1] / v[2] * v[5] / v[4]; break;
        case 4: v[4] = v[0] * v[1] / v[2] * v[5] / v[3]; break;
        default: v[5] = v[3] * v[4] * v[2] / (v[0] * v[1]); break;
    }
    if (bad(v[b], o)) return;
    VAL(o, lab[b], v[b], b % 3 == 2 ? "K" : "");
    nl(o); S(o, "P1 V1 / T1 = P2 V2 / T2");
    nl(o); S(o, "Use K for T; any matching units");
    nl(o); S(o, "for P and V. If one stays the");
    nl(o); S(o, "same, type the same number twice.");
}

static void f_gasdens(const In *in, Out *o)
{
    real D = in->v[0], P = in->v[1], T = in->v[2], M = in->v[3];
    int b = one_blank(in, 0, 3, o);
    if (b < 0) return;
    if (b == 0) D = M * P / (RATM * T);
    if (b == 1) P = D * RATM * T / M;
    if (b == 2) T = M * P / (D * RATM);
    if (b == 3) M = D * RATM * T / P;
    if (bad(D + P + T + M, o)) return;
    VAL(o, "Density", D, "g/L");
    VAL(o, "P", P, "atm");
    VAL(o, "T", T, "K");
    VAL(o, "Molar mass", M, "g/mol");
    nl(o); S(o, "M = DRT / P   (from PV = nRT)");
}

static void f_partial(const In *in, Out *o)
{
    int n = in->ln[0], i;
    real tot;
    if (!n) { MSG(o, "Type the moles of each gas"); return; }
    tot = list_sum(in->list[0], n);
    if (tot <= 0) { MSG(o, "Moles must add to more than 0"); return; }
    VAL(o, "Total moles", tot, "mol");
    for (i = 0; i < n && i < 8; i++) {
        real x = in->list[0][i] / tot;
        nl(o); S(o, "Gas "); I(o, i + 1); S(o, "\v  X = "); SFV(o, x);
        if (!in->blank[1]) { S(o, "  P = "); SFV(o, x * in->v[1]); }
    }
    nl(o); S(o, "P(gas) = X(gas) x P(total)");
}

static void f_stp(const In *in, Out *o)
{
    Comp f;
    real m, mol;
    int b;
    if (!fmass(in, 0, &f, &m, o)) return;
    if ((b = one_filled(in, 1, 3, o)) < 0) return;
    mol = !in->blank[1] ? in->v[1] / m : !in->blank[2] ? in->v[2] : in->v[3] / 22.4L;
    VAL(o, "Grams", mol * m, "g");
    VAL(o, "Moles", mol, "mol");
    VAL(o, "Liters at STP", mol * 22.4L, "L");
    nl(o); S(o, "STP: 273.15 K, 1 atm, 22.4 L/mol");
}

static void f_molarity(const In *in, Out *o)
{
    Comp f;
    real m = 0, mol = in->v[2], L = in->v[3], M = in->v[4];
    int have_f = in->txt[0][0] != 0, have_mol = !in->blank[1] || !in->blank[2], unknowns;
    if (have_f && !fmass(in, 0, &f, &m, o)) return;
    if (!in->blank[1]) {
        if (!have_f) { MSG(o, "Type the formula to use grams"); return; }
        mol = in->v[1] / m;
    }
    unknowns = !have_mol + in->blank[3] + in->blank[4];
    if (unknowns != 1) { MSG(o, unknowns ? "Leave only one of moles, L, M blank" : "Leave one of moles, L, M blank"); return; }
    if (!have_mol) mol = M * L;
    else if (in->blank[3]) L = mol / M;
    else M = mol / L;
    if (bad(mol + L + M, o)) return;
    VAL(o, "Moles", mol, "mol");
    if (have_f) VAL(o, "Grams", mol * m, "g");
    VAL(o, "Volume", L, "L");
    VAL(o, "Molarity", M, "M");
    nl(o); S(o, "M = mol / L of solution");
}

static void f_dilution(const In *in, Out *o)
{
    real M1 = in->v[0], V1 = in->v[1], M2 = in->v[2], V2 = in->v[3];
    int b = one_blank(in, 0, 3, o);
    if (b < 0) return;
    if (b == 0) M1 = M2 * V2 / V1;
    if (b == 1) V1 = M2 * V2 / M1;
    if (b == 2) M2 = M1 * V1 / V2;
    if (b == 3) V2 = M1 * V1 / M2;
    if (bad(M1 + V1 + M2 + V2, o)) return;
    VAL(o, b == 0 ? "M1" : b == 1 ? "V1" : b == 2 ? "M2" : "V2", b == 0 ? M1 : b == 1 ? V1 : b == 2 ? M2 : V2, b % 2 ? "(same units as V)" : "M");
    if (b == 1 || b == 3) { nl(o); S(o, "Water to add\t"); SFV(o, V2 - V1); }
    nl(o); S(o, "M1 V1 = M2 V2");
}

static void f_beer(const In *in, Out *o)
{
    real A = in->v[0], e = in->v[1], b = in->v[2], c = in->v[3];
    int k = one_blank(in, 0, 3, o);
    if (k < 0) return;
    if (k == 0) A = e * b * c;
    if (k == 1) e = A / (b * c);
    if (k == 2) b = A / (e * c);
    if (k == 3) c = A / (e * b);
    if (bad(A + e + b + c, o)) return;
    VAL(o, "Absorbance A", A, "");
    VAL(o, G_EPS " (absorptivity)", e, "/(M cm)");
    VAL(o, "Path length b", b, "cm");
    VAL(o, "Concentration c", c, "M");
    nl(o); S(o, "A = " G_EPS "bc: absorbance goes up");
    nl(o); S(o, "in step with concentration");
}

static void f_photon(const In *in, Out *o)
{
    real nu;
    int b = one_filled(in, 0, 2, o);
    if (b < 0) return;
    if (!in->blank[0]) nu = LIGHT / (in->v[0] * 1e-9L);
    else if (!in->blank[1]) nu = in->v[1];
    else nu = in->v[2] / PLANCK;
    if (bad(nu, o) || nu <= 0) return;
    VAL(o, "Wavelength", LIGHT / nu * 1e9L, "nm");
    VAL(o, "Frequency", nu, "Hz");
    VAL(o, "Energy/photon", PLANCK * nu, "J");
    VAL(o, "Energy/mole", PLANCK * nu * AVO / 1000, "kJ/mol");
    nl(o); S(o, "E = h" G_NU ",  c = " G_LAMBDA G_NU);
}

/* ================= Unit 4: reactions ================= */
static int equation(const In *in, int i, Eqn *e, Out *o)
{
    int r = eqn_parse(in->txt[i], e);
    if (!r) r = eqn_balance(e);
    if (r) { nl(o); S(o, chem_errmsg(r)); if (r == 2) { S(o, " "); S(o, chem_errsym); } return 0; }
    return 1;
}
static void eqn_lines(Out *o, const Eqn *e)
{
    char buf[120];
    eqn_str(e, buf, sizeof buf);
    if (strlen(buf) <= 39) { nl(o); S(o, buf); return; }
    {   /* split after the arrow */
        char *a = strstr(buf, G_ARROW);
        if (a) { char keep = a[1]; a[1] = 0; nl(o); S(o, buf); a[1] = keep; nl(o); S(o, "  "); S(o, a + 1); }
        else { nl(o); S(o, buf); }
    }
}

static void f_balance(const In *in, Out *o)
{
    static Eqn e;   /* about 500 bytes: kept off the small CE stack */
    int i, j, k;
    if (!equation(in, 0, &e, o)) return;
    eqn_lines(o, &e);
    nl(o); S(o, "Atom check (left = right):");
    for (i = 0; i < e.ns; i++)
        for (j = 0; j < e.f[i].n; j++) {
            int z = e.f[i].z[j], seen = 0;
            long l = 0, r = 0;
            for (k = 0; k < i && !seen; k++) if (count_of(&e.f[k], z)) seen = 1;
            if (seen) continue;
            for (k = 0; k < e.ns; k++) { long c = count_of(&e.f[k], z) * e.coef[k]; if (k < e.nreact) l += c; else r += c; }
            nl(o); S(o, "  "); S(o, el_sym[z]); S(o, "\v "); I(o, l); S(o, " = "); I(o, r);
        }
}

static void f_g2g(const In *in, Out *o)
{
    static Eqn e;   /* about 500 bytes: kept off the small CE stack */
    int a, b, miss;
    real ma, mb, mola, molb;
    if (!equation(in, 0, &e, o)) return;
    eqn_lines(o, &e);
    if ((a = eqn_find(&e, in->txt[1])) < 0) { MSG(o, "Given isn't in the equation"); return; }
    if ((b = eqn_find(&e, in->txt[3])) < 0) { MSG(o, "Find isn't in the equation"); return; }
    if (in->blank[2]) { MSG(o, "Type the grams given"); return; }
    ma = comp_mass(&e.f[a], &miss); mb = comp_mass(&e.f[b], &miss);
    if (miss) { nl(o); S(o, el_sym[miss]); S(o, " has no mass on the AP table"); return; }
    mola = in->v[2] / ma;
    molb = mola * e.coef[b] / e.coef[a];
    nl(o); S(o, "mol "); S(o, e.sp[a]); S(o, "\v = "); SFV(o, in->v[2]); S(o, " / "); SFV(o, ma); S(o, " = "); SFV(o, mola);
    nl(o); S(o, "ratio\v "); I(o, e.coef[b]); S(o, " "); S(o, e.sp[b]); S(o, " : "); I(o, e.coef[a]); S(o, " "); S(o, e.sp[a]);
    nl(o); S(o, "mol "); S(o, e.sp[b]); S(o, "\v = "); SFV(o, molb);
    nl(o); S(o, "grams "); S(o, e.sp[b]); S(o, "\v = "); SFV(o, molb * mb); S(o, " g");
}

static void f_limiting(const In *in, Out *o)
{
    static Eqn e;   /* about 500 bytes: kept off the small CE stack */
    int i, lim = -1, miss;
    real mol[MAXS], per, best = 0, m;
    if (!equation(in, 0, &e, o)) return;
    eqn_lines(o, &e);
    if (in->ln[1] != e.nreact) { nl(o); S(o, "Type "); I(o, e.nreact); S(o, " gram amounts, one per reactant"); return; }
    for (i = 0; i < e.nreact; i++) {
        m = comp_mass(&e.f[i], &miss);
        if (miss) { nl(o); S(o, el_sym[miss]); S(o, " has no mass on the AP table"); return; }
        mol[i] = in->list[1][i] / m;
        per = mol[i] / e.coef[i];
        nl(o); S(o, e.sp[i]); S(o, "\v "); SFV(o, mol[i]); S(o, " mol / "); I(o, e.coef[i]); S(o, " = "); SFV(o, per);
        if (lim < 0 || per < best) { best = per; lim = i; }
    }
    nl(o); S(o, "Limiting:\t"); S(o, e.sp[lim]);
    for (i = e.nreact; i < e.ns; i++) {
        m = comp_mass(&e.f[i], &miss);
        if (miss) continue;
        nl(o); S(o, "Makes "); S(o, e.sp[i]); S(o, "\v "); SFV(o, best * e.coef[i] * m); S(o, " g");
        if (i == e.nreact && !in->blank[2]) { nl(o); S(o, "Percent yield\t"); SFV(o, 100 * in->v[2] / (best * e.coef[i] * m)); S(o, "%"); }
    }
    for (i = 0; i < e.nreact; i++) {
        if (i == lim) continue;
        m = comp_mass(&e.f[i], &miss);
        nl(o); S(o, e.sp[i]); S(o, " left\v "); SFV(o, (mol[i] - best * e.coef[i]) * m); S(o, " g");
    }
}

static void f_yield(const In *in, Out *o)
{
    real a = in->v[0], t = in->v[1], p = in->v[2];
    int b = one_blank(in, 0, 2, o);
    if (b < 0) return;
    if (b == 0) a = p / 100 * t;
    if (b == 1) t = a / (p / 100);
    if (b == 2) p = 100 * a / t;
    if (bad(a + t + p, o)) return;
    VAL(o, "Actual", a, "g");
    VAL(o, "Theoretical", t, "g");
    VAL(o, "Percent yield", p, "%");
    nl(o); S(o, "% yield = actual / theoretical x 100");
}

static void f_oxnum(const In *in, Out *o)
{
    Comp f;
    int i, q = in->blank[1] ? 0 : toint(in->v[1]), unk[MAXE], nunk = 0, ox[MAXE], sum = 0, hasF, hasO, metal = 0;
    if (!formula(in, 0, &f, o)) return;
    if (f.n == 1) {
        nl(o); S(o, el_sym[f.z[0]]); S(o, "\t");
        if (q % f.c[0]) { SFV(o, (real)q / f.c[0]); S(o, " (average)"); } else { if (q > 0) S(o, "+"); I(o, q / f.c[0]); }
        nl(o); S(o, "An element by itself is 0;");
        nl(o); S(o, "a single-atom ion = its charge");
        return;
    }
    hasF = count_of(&f, 9) > 0; hasO = count_of(&f, 8) > 0;
    for (i = 0; i < f.n; i++) if (f.z[i] != 1 && is_metal(f.z[i])) metal = 1;
    for (i = 0; i < f.n; i++) {
        int z = f.z[i], k = el_kind(z), known = 1;
        if (z == 9) ox[i] = -1;
        else if (k == 0) ox[i] = 1;
        else if (k == 1) ox[i] = 2;
        else if (z == 13) ox[i] = 3;
        else if (z == 30) ox[i] = 2;
        else if (z == 47) ox[i] = 1;
        else if (z == 1) ox[i] = (metal && f.n == 2) ? -1 : 1;     /* metal hydrides: H is -1 */
        else if (z == 8 && !hasF) ox[i] = -2;
        else if (k == 6 && !hasO && !hasF) ox[i] = -1;            /* chloride, bromide, iodide */
        else known = 0;
        if (known) sum += ox[i] * f.c[i]; else unk[nunk++] = i;
    }
    if (nunk == 0 && sum != q && hasO) {
        /* peroxides like H2O2: let oxygen be the unknown */
        for (i = 0; i < f.n; i++) if (f.z[i] == 8) { sum -= ox[i] * f.c[i]; unk[nunk++] = i; }
    }
    if (nunk > 1) {
        /* last element a nonmetal from groups 15-17: its usual negative ion (Cu2S, Mg3N2) */
        int j = unk[nunk - 1], row, col;
        el_pos(f.z[j], &row, &col);
        if (j == f.n - 1 && !is_metal(f.z[j]) && col >= 15 && col <= 17) { ox[j] = col - 18; sum += ox[j] * f.c[j]; nunk--; }
    }
    if (nunk > 1) { MSG(o, "More than one unknown: the rules"); MSG(o, "can only fill in one element"); return; }
    if (nunk == 1) {
        int j = unk[0], left = q - sum;
        if (left % f.c[j]) { nl(o); S(o, el_sym[f.z[j]]); S(o, "\t"); SFV(o, (real)left / f.c[j]); S(o, " (average)"); ox[j] = 99; }
        else ox[j] = left / f.c[j];
    }
    for (i = 0; i < f.n; i++) {
        if (ox[i] == 99) continue;
        nl(o); S(o, el_sym[f.z[i]]); S(o, "\t"); if (ox[i] > 0) S(o, "+"); I(o, ox[i]);
    }
    nl(o); S(o, "Sum must equal the charge ("); I(o, q); S(o, ")");
    nl(o); S(o, "F -1, O -2, H +1, group 1 +1,");
    nl(o); S(o, "group 2 +2, Al +3; solve for the rest");
}

static void f_titr(const In *in, Out *o)
{
    real Ma = in->v[0], Va = in->v[1], Mb = in->v[2], Vb = in->v[3], r = in->blank[4] ? 1 : in->v[4];
    int b = one_blank(in, 0, 3, o);
    if (b < 0) return;
    /* moles base = r x moles acid */
    if (b == 0) Ma = Mb * Vb / (r * Va);
    if (b == 1) Va = Mb * Vb / (r * Ma);
    if (b == 2) Mb = r * Ma * Va / Vb;
    if (b == 3) Vb = r * Ma * Va / Mb;
    if (bad(Ma + Va + Mb + Vb, o)) return;
    VAL(o, b == 0 ? "Titrated M" : b == 1 ? "Titrated V" : b == 2 ? "Titrant M" : "Titrant V", b == 0 ? Ma : b == 1 ? Va : b == 2 ? Mb : Vb, b % 2 ? "(same units)" : "M");
    nl(o); S(o, "At equivalence: mol titrant =");
    nl(o); S(o, "ratio x mol of the titrated");
    nl(o); S(o, "(ratio 2 for H2SO4 with NaOH)");
}

/* ================= Unit 5: kinetics ================= */
static int order_of(real x, real *snap)
{
    real r = roundl(x * 2) / 2;
    *snap = fabsl(x - r) < 0.15L ? r : x;
    return fabsl(x - r) < 0.15L;
}

static void f_ratelaw(const In *in, Out *o)
{
    int n = in->ln[2], useB = in->ln[1] > 0, i;
    real m = 0, nb = 0, k, ms, ns;
    char t[24];
    if (n < 2 || in->ln[0] != n || (useB && in->ln[1] != n)) { MSG(o, "Same number of values in each list"); return; }
    for (i = 0; i < n; i++)
        if (in->list[0][i] <= 0 || in->list[2][i] <= 0 || (useB && in->list[1][i] <= 0)) { MSG(o, "Values must be more than 0"); return; }
    if (!useB) {
        /* least squares: ln rate = ln k + m ln[A] */
        real sx = 0, sy = 0, sxx = 0, sxy = 0, d;
        for (i = 0; i < n; i++) { real x = logl(in->list[0][i]), y = logl(in->list[2][i]); sx += x; sy += y; sxx += x * x; sxy += x * y; }
        d = n * sxx - sx * sx;
        if (fabsl(d) < 1e-12L) { MSG(o, "[A] must change between trials"); return; }
        m = (n * sxy - sx * sy) / d;
    } else {
        /* solve the normal equations for ln rate = ln k + m ln[A] + nb ln[B] */
        real s[3][4] = {{0}};
        int r, c, j;
        for (i = 0; i < n; i++) {
            real v[3] = {1, logl(in->list[0][i]), logl(in->list[1][i])}, y = logl(in->list[2][i]);
            for (r = 0; r < 3; r++) { for (c = 0; c < 3; c++) s[r][c] += v[r] * v[c]; s[r][3] += v[r] * y; }
        }
        for (c = 0; c < 3; c++) {
            int p = c;
            for (r = c + 1; r < 3; r++) if (fabsl(s[r][c]) > fabsl(s[p][c])) p = r;
            if (fabsl(s[p][c]) < 1e-12L) { MSG(o, "Need trials where only one"); MSG(o, "concentration changes"); return; }
            for (j = 0; j < 4; j++) { real t2 = s[c][j]; s[c][j] = s[p][j]; s[p][j] = t2; }
            for (r = 0; r < 3; r++) if (r != c) { real f = s[r][c] / s[c][c]; for (j = 0; j < 4; j++) s[r][j] -= f * s[c][j]; }
        }
        m = s[1][3] / s[1][1];
        nb = s[2][3] / s[2][2];
    }
    order_of(m, &ms); order_of(nb, &ns);
    /* k from the first trial with the rounded orders */
    k = in->list[2][0] / powl(in->list[0][0], ms) / (useB ? powl(in->list[1][0], ns) : 1);
    nl(o); S(o, "Order in A\t"); SFV(o, ms);
    if (useB) { nl(o); S(o, "Order in B\t"); SFV(o, ns); }
    nl(o); S(o, "rate = k[A]");
    if (ms != 1) { sig_fmtn(ms, 3, t); S(o, "^"); S(o, t); }
    if (useB && ns != 0) { S(o, "[B]"); if (ns != 1) { sig_fmtn(ns, 3, t); S(o, "^"); S(o, t); } }
    VAL(o, "k", k, "");
    {   /* units of k: M^(1-total) s^-1 */
        real tot = ms + (useB ? ns : 0);
        nl(o); S(o, "k units\t");
        if (tot == 1) S(o, "1/s");
        else if (tot == 0) S(o, "M/s");
        else { S(o, "M^"); sig_fmtn(1 - tot, 3, t); S(o, t); S(o, " s^-1"); }
    }
    nl(o); S(o, "Order = how rate changes when");
    nl(o); S(o, "that concentration changes");
}

static void f_integrated(const In *in, Out *o)
{
    int ord = toint(in->v[0]), b;
    real k = in->v[1], A0 = in->v[2], t = in->v[3], At = in->v[4], half;
    if (in->blank[0] || ord < 0 || ord > 2) { MSG(o, "Order must be 0, 1 or 2"); return; }
    if ((b = one_blank(in, 1, 4, o)) < 0) return;
    if (ord == 0) {
        if (b == 1) k = (A0 - At) / t;
        if (b == 2) A0 = At + k * t;
        if (b == 3) t = (A0 - At) / k;
        if (b == 4) At = A0 - k * t;
    } else if (ord == 1) {
        if (b == 1) k = logl(A0 / At) / t;
        if (b == 2) A0 = At * expl(k * t);
        if (b == 3) t = logl(A0 / At) / k;
        if (b == 4) At = A0 * expl(-k * t);
    } else {
        if (b == 1) k = (1 / At - 1 / A0) / t;
        if (b == 2) A0 = 1 / (1 / At - k * t);
        if (b == 3) t = (1 / At - 1 / A0) / k;
        if (b == 4) At = 1 / (1 / A0 + k * t);
    }
    if (bad(k + A0 + t + At, o)) return;
    VAL(o, "k", k, "");
    VAL(o, "[A]0", A0, "M");
    VAL(o, "t", t, "");
    VAL(o, "[A]t", At, "M");
    half = ord == 0 ? A0 / (2 * k) : ord == 1 ? 0.693L / k : 1 / (k * A0);
    VAL(o, "Half-life", half, "");
    nl(o);
    S(o, ord == 0 ? "[A]t - [A]0 = -kt" : ord == 1 ? "ln[A]t - ln[A]0 = -kt" : "1/[A]t - 1/[A]0 = kt");
    if (ord != 1) { nl(o); S(o, "(this half-life uses [A]0)"); }
}

static void f_halflife(const In *in, Out *o)
{
    real h = in->v[0], t = in->v[1], A0 = in->blank[2] ? 100 : in->v[2], f;
    if (!need(in, 2, o)) return;
    f = powl(0.5L, t / h);
    VAL(o, "Half-lives", t / h, "");
    VAL(o, "Fraction left", f, "");
    VAL(o, "Amount left", A0 * f, in->blank[2] ? "% of start" : "");
    VAL(o, "k (first order)", 0.693L / h, "");
    nl(o); S(o, "left = start x (1/2)^(t / half-life)");
    nl(o); S(o, "k = 0.693 / half-life");
}

static void f_findorder(const In *in, Out *o)
{
    int n = in->ln[0], i, j, best = 0;
    real r2[3], slope[3];
    static const char *const nm[3] = {"[A] vs t", "ln[A] vs t", "1/[A] vs t"};
    if (n < 3 || in->ln[1] != n) { MSG(o, "Same number of t and [A] (3+)"); return; }
    for (j = 0; j < 3; j++) {
        real sx = 0, sy = 0, sxx = 0, sxy = 0, syy = 0, d, cov;
        for (i = 0; i < n; i++) {
            real x = in->list[0][i], a = in->list[1][i], y;
            if (a <= 0) { MSG(o, "[A] values must be more than 0"); return; }
            y = j == 0 ? a : j == 1 ? logl(a) : 1 / a;
            sx += x; sy += y; sxx += x * x; sxy += x * y; syy += y * y;
        }
        d = n * sxx - sx * sx;
        cov = n * sxy - sx * sy;
        slope[j] = cov / d;
        r2[j] = cov * cov / (d * (n * syy - sy * sy));
        if (r2[j] > r2[best]) best = j;
    }
    for (j = 0; j < 3; j++) { nl(o); S(o, nm[j]); S(o, "\tr" G_SQ " = "); { char t[24]; sig_fmtn(r2[j], 5, t); S(o, t); } }
    nl(o); S(o, "Straightest line: order "); I(o, best);
    VAL(o, "k", best == 2 ? slope[2] : -slope[best], "");
    nl(o); S(o, best == 0 ? "slope = -k" : best == 1 ? "slope = -k" : "slope = +k");
}

/* ================= Unit 6: thermochemistry ================= */
static void f_qmct(const In *in, Out *o)
{
    real q = in->v[0], m = in->v[1], c = in->v[2], dT = in->v[3];
    int b = one_blank(in, 0, 3, o);
    if (b < 0) return;
    if (b == 0) q = m * c * dT;
    if (b == 1) m = q / (c * dT);
    if (b == 2) c = q / (m * dT);
    if (b == 3) dT = q / (m * c);
    if (bad(q + m + c + dT, o)) return;
    VAL(o, "q", q, "J");
    VAL(o, "m", m, "g");
    VAL(o, "c", c, "J/(g " G_DEG "C)");
    VAL(o, G_DELTA "T", dT, G_DEG "C");
    nl(o); S(o, "q = mc" G_DELTA "T   (water: c = 4.18)");
    nl(o); S(o, G_DELTA "T = final - initial");
}

static void f_calor(const In *in, Out *o)
{
    real q, dH;
    if (!need(in, 4, o)) return;
    q = in->v[0] * in->v[1] * in->v[2];
    VAL(o, "q solution", q, "J");
    VAL(o, "q reaction", -q, "J");
    dH = -q / 1000 / in->v[3];
    VAL(o, G_DELTA "H rxn", dH, "kJ/mol");
    nl(o); S(o, dH < 0 ? "Exothermic: solution warmed up" : "Endothermic: solution cooled down");
    nl(o); S(o, "q rxn = -q soln;  " G_DELTA "H = q rxn / mol");
}

static void f_mix(const In *in, Out *o)
{
    real a, b, tf;
    if (!need(in, 6, o)) return;
    a = in->v[0] * in->v[1];
    b = in->v[3] * in->v[4];
    tf = (a * in->v[2] + b * in->v[5]) / (a + b);
    VAL(o, "Final temp", tf, G_DEG "C");
    VAL(o, "Heat moved", fabsl(a * (tf - in->v[2])), "J");
    nl(o); S(o, "heat lost by hot = heat gained");
    nl(o); S(o, "by cold: m1c1" G_DELTA "T1 = -m2c2" G_DELTA "T2");
}

static void f_phase(const In *in, Out *o)
{
    Comp f;
    real m, mol;
    if (in->blank[1] || in->blank[2]) { MSG(o, "Fill in grams and " G_DELTA "H"); return; }
    if (!fmass(in, 0, &f, &m, o)) return;
    mol = in->v[1] / m;
    VAL(o, "Moles", mol, "mol");
    VAL(o, "q", mol * in->v[2], "kJ");
    nl(o); S(o, "q = n x " G_DELTA "H (fusion or vaporization)");
    nl(o); S(o, "Temperature stays the same while");
    nl(o); S(o, "the phase changes");
}

static void f_bonds(const In *in, Out *o)
{
    real br = list_sum(in->list[0], in->ln[0]), fo = list_sum(in->list[1], in->ln[1]);
    if (!in->ln[0] || !in->ln[1]) { MSG(o, "List the bond energies (kJ/mol)"); return; }
    VAL(o, "Broken total", br, "kJ");
    VAL(o, "Formed total", fo, "kJ");
    VAL(o, G_DELTA "H", br - fo, "kJ/mol");
    nl(o); S(o, G_DELTA "H = bonds broken - bonds formed");
    nl(o); S(o, "Repeat a bond once for each copy");
}

static void f_sumpr(const In *in, Out *o)
{
    int i;
    real p = 0, r = 0;
    if (in->ln[0] != in->ln[1] || in->ln[2] != in->ln[3]) { MSG(o, "One coefficient per value"); return; }
    for (i = 0; i < in->ln[0]; i++) p += in->list[0][i] * in->list[1][i];
    for (i = 0; i < in->ln[2]; i++) r += in->list[2][i] * in->list[3][i];
    VAL(o, "Products", p, "");
    VAL(o, "Reactants", r, "");
    VAL(o, "Change", p - r, "");
    nl(o); S(o, "= sum(n x products) - sum(reactants)");
    nl(o); S(o, "Works for " G_DELTA "Hf" G_DEG ", S" G_DEG " and " G_DELTA "Gf" G_DEG);
    nl(o); S(o, "Elements: " G_DELTA "Hf" G_DEG " = 0 (S" G_DEG " is not 0)");
}

static void f_hess(const In *in, Out *o)
{
    int i, n = in->ln[0];
    real t = 0;
    if (!n || (in->ln[1] && in->ln[1] != n)) { MSG(o, "One multiplier per " G_DELTA "H"); return; }
    for (i = 0; i < n; i++) {
        real m = in->ln[1] ? in->list[1][i] : 1;
        t += m * in->list[0][i];
        nl(o); S(o, "step "); I(o, i + 1); S(o, "\v  "); SFV(o, in->list[0][i]); S(o, " x "); SFV(o, m); S(o, " = "); SFV(o, m * in->list[0][i]);
    }
    VAL(o, G_DELTA "H total", t, "kJ");
    nl(o); S(o, "Reverse a step: multiply by -1");
    nl(o); S(o, "Double it: multiply by 2");
}

/* ================= Unit 7: equilibrium ================= */
static real kexpr(const real *pc, const real *pn, int np, const real *rc, const real *rn, int nr)
{
    real k = 1;
    int i;
    for (i = 0; i < np; i++) k *= kit_pow(pc[i], pn ? pn[i] : 1);
    for (i = 0; i < nr; i++) k /= kit_pow(rc[i], rn ? rn[i] : 1);
    return k;
}

static void f_kcalc(const In *in, Out *o)
{
    real k;
    if (!in->ln[0] || (in->ln[1] && in->ln[1] != in->ln[0]) || (in->ln[3] && in->ln[3] != in->ln[2])) { MSG(o, "One coefficient per amount"); return; }
    k = kexpr(in->list[0], in->ln[1] ? in->list[1] : 0, in->ln[0], in->list[2], in->ln[3] ? in->list[3] : 0, in->ln[2]);
    if (bad(k, o)) return;
    VAL(o, "K (or Q)", k, "");
    nl(o); S(o, "K = [products]^coef / [reactants]");
    nl(o); S(o, "Leave out solids and liquids.");
    nl(o); S(o, "Pressures give Kp.");
    nl(o); S(o, k > 1 ? "K > 1: products favored" : "K < 1: reactants favored");
}

static void f_qk(const In *in, Out *o)
{
    if (!need(in, 2, o)) return;
    if (fabsl(in->v[0] - in->v[1]) <= 1e-9L * in->v[1]) { MSG(o, "Q = K: at equilibrium"); return; }
    if (in->v[0] < in->v[1]) {
        MSG(o, "Q < K: shifts right (forward)");
        MSG(o, "more products form until Q = K");
    } else {
        MSG(o, "Q > K: shifts left (reverse)");
        MSG(o, "more reactants form until Q = K");
    }
}

static void f_kchange(const In *in, Out *o)
{
    real k, n;
    if (!need(in, 1, o)) return;
    n = in->blank[1] ? 1 : in->v[1];
    k = kit_pow(in->v[0], n);
    VAL(o, "New K", k, "");
    nl(o); S(o, "multiply coefficients by n: K^n");
    nl(o); S(o, "reverse: 1/K (use n = -1)");
    nl(o); S(o, "add reactions: multiply the Ks");
}

static void f_kpkc(const In *in, Out *o)
{
    real Kc = in->v[0], Kp = in->v[1], T = in->v[2], dn = in->v[3];
    int b = one_blank(in, 0, 1, o);
    if (b < 0) return;
    if (in->blank[2] || in->blank[3]) { MSG(o, "Fill in T and " G_DELTA "n"); return; }
    if (b == 0) Kc = Kp / kit_pow(RATM * T, dn);
    else Kp = Kc * kit_pow(RATM * T, dn);
    VAL(o, "Kc", Kc, "");
    VAL(o, "Kp", Kp, "");
    nl(o); S(o, "Kp = Kc (RT)^" G_DELTA "n, R = 0.08206");
    nl(o); S(o, G_DELTA "n = mol gas products - reactants");
}

/* ICE table: one unknown x = how far the forward reaction goes */
static void f_ice(const In *in, Out *o)
{
    int nr = in->ln[0], np = in->ln[2], i, it;
    real K = in->v[4], lo, hi, x = 0, f0;
    const real *rc = in->list[0], *r0 = in->list[1], *pc = in->list[2], *p0 = in->list[3];
    if (!nr || !np || in->ln[1] != nr || in->ln[3] != np) { MSG(o, "Each coefficient needs a start amount"); return; }
    if (in->blank[4] || K <= 0) { MSG(o, "Type K (more than 0)"); return; }
    hi = 1e300L; lo = -1e300L;
    for (i = 0; i < nr; i++) { if (rc[i] <= 0) { MSG(o, "Coefficients must be positive"); return; } if (r0[i] / rc[i] < hi) hi = r0[i] / rc[i]; }
    for (i = 0; i < np; i++) { if (pc[i] <= 0) { MSG(o, "Coefficients must be positive"); return; } if (-p0[i] / pc[i] > lo) lo = -p0[i] / pc[i]; }
    if (lo >= hi) { MSG(o, "Start amounts can't all be 0"); return; }
    /* ln Q(x) - ln K is decreasing in x on (lo, hi): bisect */
    for (it = 0; it < 200; it++) {
        real lq = 0;
        x = (lo + hi) / 2;
        for (i = 0; i < np; i++) lq += pc[i] * logl(p0[i] + pc[i] * x);
        for (i = 0; i < nr; i++) lq -= rc[i] * logl(r0[i] - rc[i] * x);
        f0 = lq - logl(K);
        if (is_bad(f0)) f0 = (p0[0] + pc[0] * x <= 0) ? -1 : 1;
        if (f0 > 0) hi = x; else lo = x;
    }
    VAL(o, "x", x, "M");
    nl(o); S(o, "Equilibrium amounts:");
    for (i = 0; i < nr; i++) { nl(o); S(o, "  reactant "); I(o, i + 1); S(o, "\t"); SFV(o, r0[i] - rc[i] * x); }
    for (i = 0; i < np; i++) { nl(o); S(o, "  product "); I(o, i + 1); S(o, "\t"); SFV(o, p0[i] + pc[i] * x); }
    nl(o); S(o, "Reactants -coef*x, products +coef*x");
    if (x < 0) { nl(o); S(o, "x < 0: it shifted left (Q > K)"); }
    for (i = 0; i < nr; i++)
        if (r0[i] > 0 && fabsl(rc[i] * x) / r0[i] < 0.05L) { nl(o); S(o, "5% rule OK: small-x shortcut works"); break; }
}

static void f_ksp(const In *in, Out *o)
{
    real a = in->v[0], b = in->v[1], K = in->v[2], s = in->v[3], c = in->blank[4] ? 0 : in->v[4];
    int which = in->blank[5] ? 0 : toint(in->v[5]), k;
    if (in->blank[0] || in->blank[1]) { MSG(o, "Type the ion counts (Ag2CrO4: 2, 1)"); return; }
    if ((k = one_blank(in, 2, 3, o)) < 0) return;
    if (c > 0 && which != 1 && which != 2) { MSG(o, "Common ion: 1 = cation, 2 = anion"); return; }
    if (k == 2) K = kit_pow(a * s + (which == 1 ? c : 0), a) * kit_pow(b * s + (which == 2 ? c : 0), b);
    else {
        real lo = 0, hi = 1;
        int it;
        while (kit_pow(a * hi + (which == 1 ? c : 0), a) * kit_pow(b * hi + (which == 2 ? c : 0), b) < K && hi < 1e6L) hi *= 2;
        for (it = 0; it < 200; it++) {
            real m = (lo + hi) / 2;
            if (kit_pow(a * m + (which == 1 ? c : 0), a) * kit_pow(b * m + (which == 2 ? c : 0), b) < K) lo = m; else hi = m;
        }
        s = (lo + hi) / 2;
    }
    if (bad(K + s, o)) return;
    VAL(o, "Ksp", K, "");
    VAL(o, "Molar solubility", s, "M");
    VAL(o, "[cation]", a * s + (which == 1 ? c : 0), "M");
    VAL(o, "[anion]", b * s + (which == 2 ? c : 0), "M");
    nl(o); S(o, "Ksp = (" ); SFV(o, a); S(o, "s)^"); SFV(o, a); S(o, " (");  SFV(o, b); S(o, "s)^"); SFV(o, b);
    if (c > 0) { nl(o); S(o, "Common ion lowers solubility"); }
}

static void f_precip(const In *in, Out *o)
{
    real Q;
    if (!need(in, 5, o)) return;
    Q = kit_pow(in->v[2], in->v[0]) * kit_pow(in->v[3], in->v[1]);
    VAL(o, "Q", Q, "");
    VAL(o, "Ksp", in->v[4], "");
    MSG(o, Q > in->v[4] ? "Q > Ksp: a precipitate forms" : "Q <= Ksp: no precipitate");
    nl(o); S(o, "Use concentrations AFTER mixing");
}

/* ================= Unit 8: acids and bases ================= */
static void ph_lines(Out *o, real H)
{
    real OH = KW / H;
    VAL(o, "pH", -log10l(H), "");
    VAL(o, "pOH", 14 + log10l(H), "");
    VAL(o, "[H3O+]", H, "M");
    VAL(o, "[OH-]", OH, "M");
    MSG(o, H > 1.0000001e-7L ? "Acidic (pH < 7)" : H < 0.9999999e-7L ? "Basic (pH > 7)" : "Neutral (pH = 7)");
}

static void f_phconv(const In *in, Out *o)
{
    real H;
    int b = -1, i, filled = 0;
    for (i = 0; i < 4; i++) if (!in->blank[i]) { filled++; if (b < 0) b = i; }
    if (filled != 1) { MSG(o, filled ? "Fill in just one box" : "Fill in any one box"); return; }
    if (b == 0) H = powl(10, -in->v[0]);
    else if (b == 1) H = KW / powl(10, -in->v[1]);
    else if (b == 2) H = in->v[2];
    else H = KW / in->v[3];
    if (H <= 0 || bad(H, o)) { if (H <= 0) MSG(o, "Concentrations must be > 0"); return; }
    ph_lines(o, H);
    nl(o); S(o, "pH + pOH = 14 at 25" G_DEG "C");
}

static void f_strong(const In *in, Out *o)
{
    int n = in->blank[2] ? 1 : toint(in->v[2]);
    if (in->blank[0] == in->blank[1]) { MSG(o, "Fill in acid OR base, not both"); return; }
    if (!in->blank[0]) ph_lines(o, in->v[0] * n);
    else ph_lines(o, KW / (in->v[1] * n));
    nl(o); S(o, "Strong = 100% ionized,");
    nl(o); S(o, "so [H3O+] = M x H+ per formula");
}

static real weak_x(real K, real C)
{
    /* x^2 / (C - x) = K  ->  x = (-K + sqrt(K^2 + 4KC)) / 2 */
    return (-K + sqrtl(K * K + 4 * K * C)) / 2;
}

static void f_weak(const In *in, Out *o)
{
    real K = in->v[0], C = in->v[1], x, approx;
    int base = !in->blank[2] && in->v[2] == 2;
    if (!need(in, 2, o)) return;
    x = weak_x(K, C);
    approx = sqrtl(K * C);
    VAL(o, base ? "[OH-] = x" : "[H3O+] = x", x, "M");
    if (base) ph_lines(o, KW / x); else ph_lines(o, x);
    VAL(o, "% ionized", 100 * x / C, "%");
    nl(o); S(o, base ? "Kb = x" G_SQ "/(C - x), solved exactly" : "Ka = x" G_SQ "/(C - x), solved exactly");
    nl(o); S(o, "Shortcut x = " G_SQRT "(KC) = "); SFV(o, approx);
    if (100 * x / C < 5) S(o, " (OK)");
}

static void f_kafromph(const In *in, Out *o)
{
    real C = in->v[0], H, Ka;
    int base = !in->blank[2] && in->v[2] == 2;
    if (!need(in, 2, o)) return;
    H = powl(10, -(base ? 14 - in->v[1] : in->v[1]));
    Ka = H * H / (C - H);
    if (Ka <= 0 || bad(Ka, o)) { MSG(o, "pH is too strong for that C"); return; }
    VAL(o, base ? "[OH-]" : "[H3O+]", H, "M");
    VAL(o, base ? "Kb" : "Ka", Ka, "");
    VAL(o, base ? "pKb" : "pKa", -log10l(Ka), "");
    VAL(o, "% ionized", 100 * H / C, "%");
    nl(o); S(o, base ? "Kb = [OH-]" G_SQ " / (C - [OH-])" : "Ka = [H3O+]" G_SQ " / (C - [H3O+])");
}

static void f_kakb(const In *in, Out *o)
{
    real Ka;
    int b = -1, i, filled = 0;
    for (i = 0; i < 4; i++) if (!in->blank[i]) { filled++; if (b < 0) b = i; }
    if (filled != 1) { MSG(o, filled ? "Fill in just one box" : "Fill in any one box"); return; }
    Ka = b == 0 ? in->v[0] : b == 1 ? KW / in->v[1] : b == 2 ? powl(10, -in->v[2]) : KW / powl(10, -in->v[3]);
    if (bad(Ka, o)) return;
    VAL(o, "Ka", Ka, "");
    VAL(o, "Kb", KW / Ka, "");
    VAL(o, "pKa", -log10l(Ka), "");
    VAL(o, "pKb", 14 + log10l(Ka), "");
    nl(o); S(o, "Ka x Kb = Kw = 1.0E-14");
    nl(o); S(o, "pKa + pKb = 14  (for a conjugate pair)");
}

static void f_titration(const In *in, Out *o)
{
    real Ma = in->v[0], Va = in->v[1] / 1000, Ka = in->v[2], Mb = in->v[3], Vb = in->v[4] / 1000;
    real na, nb, Vt, H, veq;
    int strong = in->blank[2];
    if (in->blank[0] || in->blank[1] || in->blank[3] || in->blank[4]) { MSG(o, "Fill in all but Ka (blank = strong)"); return; }
    na = Ma * Va; nb = Mb * Vb; Vt = Va + Vb;
    veq = na / Mb * 1000;
    VAL(o, "Equivalence at", veq, "mL base");
    if (nb < na * (1 - 1e-9L)) {
        if (strong) { H = (na - nb) / Vt; nl(o); S(o, "Before equivalence: extra H3O+"); }
        else if (nb == 0) { H = weak_x(Ka, na / Va); nl(o); S(o, "Start: weak acid alone"); }
        else {
            H = Ka * (na - nb) / nb;
            nl(o); S(o, "Buffer region: pH = pKa + log(A-/HA)");
            if (fabsl(nb - na / 2) < 1e-9L * na) { nl(o); S(o, "Half-equivalence: pH = pKa"); }
        }
    } else if (nb <= na * (1 + 1e-9L)) {
        if (strong) { H = 1e-7L; nl(o); S(o, "Equivalence: neutral salt"); }
        else { real OH = weak_x(KW / Ka, na / Vt); H = KW / OH; nl(o); S(o, "Equivalence: A- makes it basic"); }
    } else { H = KW / ((nb - na) / Vt); nl(o); S(o, "After equivalence: extra OH-"); }
    VAL(o, "pH", -log10l(H), "");
    VAL(o, "Total volume", Vt * 1000, "mL");
    nl(o); S(o, "(acid in the flask, strong base added)");
}

static void f_buffer(const In *in, Out *o)
{
    real pKa = in->v[0], A = in->v[1], HA = in->v[2], pH = in->v[3];
    int b;
    if (in->blank[0]) { MSG(o, "Type pKa (pKa = -log Ka)"); return; }
    if ((b = one_blank(in, 1, 3, o)) < 0) return;
    if (b == 1) A = HA * powl(10, pH - pKa);
    if (b == 2) HA = A / powl(10, pH - pKa);
    if (b == 3) pH = pKa + log10l(A / HA);
    if (bad(A + HA + pH, o)) return;
    VAL(o, "pH", pH, "");
    VAL(o, "[A-]", A, "");
    VAL(o, "[HA]", HA, "");
    VAL(o, "[A-]/[HA]", A / HA, "");
    nl(o); S(o, "pH = pKa + log([A-]/[HA])");
    nl(o); S(o, "Moles work too (same volume)");
}

static void f_bufadd(const In *in, Out *o)
{
    real pKa = in->v[0], HA = in->v[1], A = in->v[2], add = in->v[3], before, after;
    if (!need(in, 4, o)) return;
    before = pKa + log10l(A / HA);
    HA -= add; A += add;
    if (HA <= 0 || A <= 0) {
        MSG(o, "Too much added: the buffer is used up");
        if (HA <= 0) { nl(o); S(o, "Extra OH- (mol)\t"); SFV(o, -HA); }
        else { nl(o); S(o, "Extra H3O+ (mol)\t"); SFV(o, -A); }
        return;
    }
    VAL(o, "pH before", before, "");
    VAL(o, "mol HA after", HA, "");
    VAL(o, "mol A- after", A, "");
    after = pKa + log10l(A / HA);
    VAL(o, "pH after", after, "");
    nl(o); S(o, "Strong base: HA + OH- " G_ARROW " A- + H2O");
    nl(o); S(o, "Strong acid: type a negative amount");
}

/* ================= Unit 9: thermodynamics and electrochemistry ================= */
static void f_gibbs(const In *in, Out *o)
{
    real H = in->v[0], T = in->v[1], Sv = in->v[2] / 1000, G = in->v[3];
    int b = one_blank(in, 0, 3, o);
    if (b < 0) return;
    if (b == 0) H = G + T * Sv;
    if (b == 1) T = (H - G) / Sv;
    if (b == 2) Sv = (H - G) / T;
    if (b == 3) G = H - T * Sv;
    if (bad(H + T + Sv + G, o)) return;
    VAL(o, G_DELTA "H", H, "kJ/mol");
    VAL(o, "T", T, "K");
    VAL(o, G_DELTA "S", Sv * 1000, "J/(mol K)");
    VAL(o, G_DELTA "G", G, "kJ/mol");
    MSG(o, G < 0 ? G_DELTA "G < 0: thermodynamically favored" : G > 0 ? G_DELTA "G > 0: not favored" : G_DELTA "G = 0: at equilibrium");
    nl(o); S(o, G_DELTA "G = " G_DELTA "H - T" G_DELTA "S  (S in kJ: /1000)");
}

static void f_favor(const In *in, Out *o)
{
    real H = in->v[0], Sv = in->v[1];
    if (!need(in, 2, o)) return;
    if (H < 0 && Sv > 0) MSG(o, "Favored at ALL temperatures");
    else if (H > 0 && Sv < 0) MSG(o, "Favored at NO temperature");
    else {
        real T = H * 1000 / Sv;
        nl(o); S(o, "Crossover T\t"); SFV(o, T); S(o, " K");
        MSG(o, H < 0 ? "Favored BELOW that temperature" : "Favored ABOVE that temperature");
    }
    nl(o); S(o, G_DELTA "H-, " G_DELTA "S+: always   " G_DELTA "H+, " G_DELTA "S-: never");
    nl(o); S(o, G_DELTA "H-, " G_DELTA "S-: low T    " G_DELTA "H+, " G_DELTA "S+: high T");
}

static void f_gk(const In *in, Out *o)
{
    real G = in->v[0], T = in->blank[1] ? 298 : in->v[1], K = in->v[2];
    if (in->blank[0] == in->blank[2]) { MSG(o, "Fill in " G_DELTA "G" G_DEG " OR K"); return; }
    if (in->blank[0]) G = -RGAS * T * logl(K) / 1000;
    else K = expl(-G * 1000 / (RGAS * T));
    if (bad(G + K, o)) return;
    VAL(o, G_DELTA "G" G_DEG, G, "kJ/mol");
    VAL(o, "K", K, "");
    VAL(o, "T", T, "K");
    nl(o); S(o, G_DELTA "G" G_DEG " = -RT ln K,  R = 8.314 J");
    MSG(o, K > 1 ? "K > 1, " G_DELTA "G" G_DEG " < 0: products favored" : "K < 1, " G_DELTA "G" G_DEG " > 0: reactants favored");
}

static void f_cell(const In *in, Out *o)
{
    real E = in->v[0] - in->v[1], n = in->v[2], G, T = 298;
    if (!need(in, 3, o)) return;
    G = -n * FARADAY * E / 1000;
    VAL(o, "E" G_DEG "cell", E, "V");
    VAL(o, G_DELTA "G" G_DEG, G, "kJ/mol");
    VAL(o, "K", expl(n * FARADAY * E / (RGAS * T)), "");
    MSG(o, E > 0 ? "E" G_DEG " > 0: galvanic (favored)" : "E" G_DEG " < 0: needs electrolysis");
    nl(o); S(o, "E" G_DEG "cell = E" G_DEG "cathode - E" G_DEG "anode");
    nl(o); S(o, G_DELTA "G" G_DEG " = -nFE" G_DEG ", F = 96485");
    nl(o); S(o, "Don't multiply E" G_DEG " by coefficients");
}

static void f_nernst(const In *in, Out *o)
{
    real E0 = in->v[0], n = in->v[1], Q = in->v[2], T = in->blank[3] ? 298 : in->v[3], E;
    if (!need(in, 3, o)) return;
    E = E0 - RGAS * T / (n * FARADAY) * logl(Q);
    VAL(o, "Ecell", E, "V");
    nl(o); S(o, "E = E" G_DEG " - (RT/nF) ln Q");
    MSG(o, Q < 1 ? "Q < 1: E is above E" G_DEG : Q > 1 ? "Q > 1: E is below E" G_DEG : "Q = 1: E = E" G_DEG);
}

static void f_faraday(const In *in, Out *o)
{
    Comp f;
    real m, ne = in->v[1], I_ = in->v[2], t = in->v[3], g = in->v[4], mol_e;
    int b;
    if (in->blank[1]) { MSG(o, "Type e- per atom (Cu2+ = 2)"); return; }
    if (!fmass(in, 0, &f, &m, o)) return;
    if ((b = one_blank(in, 2, 4, o)) < 0) return;
    if (b == 4) g = I_ * t / FARADAY / ne * m;
    if (b == 3) t = g / m * ne * FARADAY / I_;
    if (b == 2) I_ = g / m * ne * FARADAY / t;
    if (bad(g + t + I_, o)) return;
    mol_e = I_ * t / FARADAY;
    VAL(o, "Charge q", I_ * t, "C");
    VAL(o, "Moles e-", mol_e, "mol");
    VAL(o, "Moles metal", mol_e / ne, "mol");
    VAL(o, "Grams", g, "g");
    VAL(o, "Current", I_, "A");
    VAL(o, "Time", t, "s");
    nl(o); S(o, "q = It,  mol e- = q / 96485");
}

/* ================= Toolbox ================= */
static void f_pressure(const In *in, Out *o)
{
    real atm;
    int b = -1, i, filled = 0;
    for (i = 0; i < 3; i++) if (!in->blank[i]) { filled++; if (b < 0) b = i; }
    if (filled != 1) { MSG(o, filled ? "Fill in just one box" : "Fill in any one box"); return; }
    atm = b == 0 ? in->v[0] : b == 1 ? in->v[1] / 760 : in->v[2] / 101.325L;
    VAL(o, "atm", atm, "");
    VAL(o, "torr = mm Hg", atm * 760, "");
    VAL(o, "kPa", atm * 101.325L, "");
    nl(o); S(o, "1 atm = 760 torr = 101.325 kPa");
}

static void f_temp(const In *in, Out *o)
{
    real C;
    int b = -1, i, filled = 0;
    for (i = 0; i < 3; i++) if (!in->blank[i]) { filled++; if (b < 0) b = i; }
    if (filled != 1) { MSG(o, filled ? "Fill in just one box" : "Fill in any one box"); return; }
    C = b == 0 ? in->v[0] : b == 1 ? in->v[1] - 273.15L : (in->v[2] - 32) * 5 / 9;
    VAL(o, G_DEG "C", C, "");
    VAL(o, "K", C + 273.15L, "");
    VAL(o, G_DEG "F", C * 9 / 5 + 32, "");
    nl(o); S(o, "K = " G_DEG "C + 273.15");
}

static void f_sigfigs(const In *in, Out *o)
{
    const char *s = in->txt[0];
    int n = 0, started = 0, dot = 0, trail = 0, i;
    real v;
    char t[24];
    for (i = 0; s[i] && s[i] != 'E' && s[i] != 'e'; i++) {
        char c = s[i];
        if (c == '.') { dot = 1; continue; }
        if (c == '-' || c == ' ') continue;
        if (c < '0' || c > '9') { MSG(o, "Type a number, like 0.00450"); return; }
        if (c != '0') { started = 1; n += trail + 1; trail = 0; }
        else if (started) { if (dot) n++; else trail++; }
    }
    if (dot && started) n += trail, trail = 0;
    if (!started) { MSG(o, "Type a number, like 0.00450"); return; }
    nl(o); S(o, "Sig figs\t"); I(o, n);
    if (trail) { nl(o); S(o, "(trailing zeros with no decimal"); nl(o); S(o, " point are not counted)"); }
    if (!expr_eval(s, 0, 0, &v)) return;
    if (!in->blank[1]) {
        int k = toint(in->v[1]);
        if (k < 1 || k > 9) { MSG(o, "Round to 1 to 9 sig figs"); return; }
        sig_fmtn(v, k, t);
        nl(o); S(o, "Rounded\t"); S(o, t);
    }
    nl(o); S(o, "x / : answer has the fewest sig figs");
    nl(o); S(o, "+ - : answer has the fewest decimals");
}
