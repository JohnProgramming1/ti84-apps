/* PC test harness for MATHKIT: scripted keys + screenshots, and answer checks. */
#define _GNU_SOURCE
#include "../src/kit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <stdarg.h>

uint16_t host_fb[320 * 240];
static const char *script;
static const char *outdir;
static jmp_buf done;
static int shot;

static void dump(const char *name)
{
    char path[256];
    snprintf(path, sizeof path, "%s/%s.ppm", outdir, name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n320 240\n255\n");
    for (int i = 0; i < 320 * 240; i++) {
        uint16_t c = host_fb[i];
        unsigned char rgb[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

/* script: U D L R E(enter) C(clear) B(del) Q(quit) N(neg) V(sqrt) W(squared) S(screenshot); others literal */
int plat_key(void)
{
    for (;;) {
        char ch = *script;
        if (!ch) longjmp(done, 1);
        script++;
        switch (ch) {
            case 'U': return K_UP;
            case 'D': return K_DOWN;
            case 'L': return K_LEFT;
            case 'R': return K_RIGHT;
            case 'E': return K_ENTER;
            case 'C': return K_CLEAR;
            case 'B': return K_DEL;
            case 'Q': return K_QUIT;
            case 'N': return K_NEG;
            case 'V': return K_SQRT;
            case 'W': return K_SQUARE;
            case 'G': return K_VIEW;
            case '`': { char lit = *script; if (!lit) longjmp(done, 1); script++; return lit; }
            case 'S': { char n[16]; snprintf(n, sizeof n, "shot%02d", shot++); dump(n); break; }
            default: return ch;
        }
    }
}

int kit_shift;
int plat_load(unsigned char *t) { (void)t; return 0; }
void plat_save(const unsigned char *t) { (void)t; }
extern char bufs[MAXF][62];
extern In in;
extern Out out;
int calc_inputs(const Calc *c);

static int fails, checks;
static const Calc *find(const char *name)
{
    if (!strcmp(name, calculator_calc.name)) return &calculator_calc;
    for (int c = 0; c < NCAT; c++)
        for (int i = 0; i < categories[c].n; i++)
            if (!strcmp(categories[c].calcs[i].name, name)) return &categories[c].calcs[i];
    return 0;
}
static char res[1024];
/* run a calculator with its boxes filled as typed ("" = empty); result lines joined by '\n', tab shown as '|' */
static const char *run(const char *name, ...)
{
    const Calc *c = find(name);
    res[0] = 0;
    if (!c) { printf("FAIL no calculator named %s\n", name); fails++; return res; }
    va_list ap; va_start(ap, name);
    for (int i = 0; i < c->nin; i++) strcpy(bufs[i], va_arg(ap, const char *));
    va_end(ap);
    if (!calc_inputs(c)) { strcpy(res, "<incomplete>"); return res; }
    out.n = 0; out.pos = 0;
    c->fn(&in, &out);
    if (out.n >= OUTL) { printf("FAIL %s: %d result lines fills the buffer\n", name, out.n); fails++; }
    for (int i = 0; i < out.n; i++) {
        int vis = 0;
        for (char *p = out.line[i]; *p; p++) { if (*p == '\001') continue; if (*p == '\t') { int col = vis + 1; if (col < 14) col = 14; vis = col; } else if (*p == '\v') vis++; else vis++; }
        if (vis > 39) { printf("FAIL %s: line too wide (%d): %s\n", name, vis, out.line[i]); fails++; }
        strcat(res, out.line[i]); strcat(res, "\n");
    }
    { static FILE *dump; if (!dump && getenv("MTDUMP")) dump = fopen(getenv("MTDUMP"), "w");
      if (dump) for (int i = 0; i < out.n; i++) { char *t = strchr(out.line[i], '\t'); if (!t) t = strchr(out.line[i], '\v');
          if (t) { *t = 0; fprintf(dump, "%s\n%s\n", out.line[i], t + 1); *t = '\t'; } else fprintf(dump, "%s\n", out.line[i]); } }
    for (char *p = res; *p; p++) if (*p == '\t' || *p == '\v') *p = '|';
    return res;
}
static void has(const char *r, const char *want)
{
    checks++;
    if (!strstr(r, want)) { fails++; printf("FAIL wanted \"%s\" in:\n%s\n", want, r); }
}
static void hasnt(const char *r, const char *bad)
{
    checks++;
    if (strstr(r, bad)) { fails++; printf("FAIL did not want \"%s\" in:\n%s\n", bad, r); }
}
#define T(want, ...) has(run(__VA_ARGS__), want)

int main(int argc, char **argv)
{
    outdir = argc > 2 ? argv[2] : ".";
    if (argc > 1 && strcmp(argv[1], "check")) {
        script = argv[1];
        if (!setjmp(done)) app_run();
        dump("final");
        return 0;
    }
    /* layout limits */
    for (int c = -1; c < NCAT; c++)
        for (int i = 0; i < (c < 0 ? 1 : categories[c].n); i++) {
            const Calc *k = c < 0 ? &calculator_calc : &categories[c].calcs[i];
            #define LIM(s, n, what) if ((s) && strlen(s) > (n)) { fails++; printf("FAIL too long (%s): %s\n", what, s); }
            LIM(k->name, 32, "name") LIM(k->formula, 39, "formula") LIM(k->hint, 39, "hint")
            if (!k->fn || !k->nin || k->nin > MAXF) { fails++; printf("FAIL setup: %s\n", k->name); }
            for (int j = 0; j < k->nin; j++) { LIM(k->in[j], k->type[j] == T_NUM ? 23 : 10, "label") if (!k->in[j]) { fails++; printf("FAIL null label %s\n", k->name); } }
        }
    const char *r;
    /* ---- engine ---- */
    T("=|2\n", "Calculator", "log(100)"); T("=|1\n", "Calculator", "ln(e)"); T("=|100\n", "Calculator", "10^(2)");
    T("Sig figs|1.204E24", "Calculator", "6.022E23*2"); T("=|1.8E-5", "Calculator", "1.8E-5");
    /* ---- Unit 1 ---- */
    r = run("1.1 Molar mass", "Ca(NO3)2"); has(r, "Molar mass|164.1 g/mol"); has(r, "Ca 1 x 40.08 = 40.08  24.42%"); has(r, "O  6 x 16 = 96  58.5%");
    T("Molar mass|249.7 g/mol", "1.1 Molar mass", "CuSO4*5H2O");
    T("Not an element: Xx", "1.1 Molar mass", "Xx"); T("A count can't be 0", "1.1 Molar mass", "C0O2"); T("A number there is too big", "1.1 Molar mass", "((H999)999)999"); T("Start symbols with a capital", "1.1 Molar mass", "nacl");
    r = run("1.1 Grams, moles, particles", "H2O", "36.032", "", ""); has(r, "Moles|2 mol"); has(r, "Particles|1.204E24"); has(r, "Atoms|3.613E24");
    T("Grams|58.44 g", "1.1 Grams, moles, particles", "NaCl", "", "1", "");
    T("Fill in one of the boxes", "1.1 Grams, moles, particles", "NaCl", "", "", "");
    T("Average mass|63.55 amu", "1.2 Average atomic mass", "62.93,64.93", "69.15,30.85");
    T("Average mass|63.55 amu", "1.2 Average atomic mass", "62.93,64.93", "0.6915,0.3085");
    r = run("1.3 Empirical formula", "C H O", "40,6.71,53.3", "180"); has(r, "Empirical|CH2O"); has(r, "Molecular|C6H12O6"); has(r, "Multiply by|6");
    r = run("1.3 Empirical formula", "Fe O", "69.94,30.06", ""); has(r, "Empirical|Fe2O3"); has(r, "x 2 to make whole");
    T("Mass percent|88.81 %", "1.3 Element in a sample", "H2O", "100", "O");
    T("Grams of element|88.81 g", "1.3 Element in a sample", "H2O", "100", "O");
    r = run("1.5 Electron configuration", "Fe", "3"); has(r, "Short:|[Ar]3d5"); has(r, "Unpaired e-|5");
    r = run("1.5 Electron configuration", "Cu", ""); has(r, "[Ar]4s1 3d10"); has(r, "group 11");
    r = run("1.5 Electron configuration", "17", "-1"); has(r, "[Ar]\n"); has(r, "diamagnetic");
    T("Valence e-|6", "1.5 Electron configuration", "O", ""); T("Unpaired e-|4", "1.5 Electron configuration", "fe", "2"); T("d electrons|6", "1.5 Electron configuration", "Fe", "2");
    T("Bigger radius|Na", "1.7 Compare two elements", "Na", "Mg"); T("Higher IE, EN|Cl", "1.7 Compare two elements", "Cl", "Br");
    /* ---- Unit 2 ---- */
    T("Metal + nonmetal: ionic", "2.1 Bond type", "Na", "Cl"); T("Nonpolar covalent", "2.1 Bond type", "C", "H");
    r = run("2.1 Bond type", "H", "O"); has(r, "Polar covalent"); has(r, G_DSML "- on O");
    T("Total valence e-|32", "2.5 Valence electrons", "SO4", "-2"); T("Total valence e-|8", "2.5 Valence electrons", "NH4", "1");
    r = run("2.7 VSEPR shape", "SF4", ""); has(r, "Shape|seesaw"); has(r, "Hybridization|sp3d"); has(r, "Polarity|polar");
    r = run("2.7 VSEPR shape", "NH3", ""); has(r, "Shape|trigonal pyramidal"); has(r, "Lone pairs|1 on N");
    r = run("2.7 VSEPR shape", "CO2", ""); has(r, "Shape|linear"); has(r, "nonpolar");
    r = run("2.7 VSEPR shape", "H2O", ""); has(r, "Shape|bent"); has(r, "Polarity|polar"); has(r, "109.5");
    r = run("2.7 VSEPR shape", "XeF4", ""); has(r, "square planar"); has(r, "nonpolar");
    T("Shape|tetrahedral", "2.7 VSEPR shape", "SO4", "-2"); T("Shape|trigonal planar", "2.7 VSEPR shape", "NO3", "-1");
    T("Shape|T-shaped", "2.7 VSEPR shape", "ClF3", ""); T("Shape|octahedral", "2.7 VSEPR shape", "SF6", "");
    T("Shape|linear", "2.7 VSEPR shape", "XeF2", ""); T("Shape|trigonal bipyramidal", "2.7 VSEPR shape", "PCl5", "");
    T("Polarity|polar", "2.7 VSEPR shape", "CH3Cl", ""); T("Polarity|nonpolar", "2.7 VSEPR shape", "CH4", "");
    T("Formal charge|0", "2.6 Formal charge", "6", "4", "2"); T("Formal charge|-1", "2.6 Formal charge", "6", "6", "1");
    /* ---- Unit 3 ---- */
    T("V|32.82 L", "3.4 Ideal gas: PV = nRT", "1.5", "", "2", "300");
    T("n|1 mol", "3.4 Ideal gas: PV = nRT", "1", "22.414", "", "273.15");
    T("V2|2", "3.4 Combined gas law", "1", "2", "300", "2", "", "600");
    T("T2|600 K", "3.4 Combined gas law", "1", "2", "300", "1", "4", "");
    T("Density|1.428 g/L", "3.4 Gas density, molar mass", "", "1", "273.15", "32");
    r = run("3.4 Partial pressures", "1,3", "4"); has(r, "X = 0.25  P = 1"); has(r, "X = 0.75  P = 3");
    T("Liters at STP|22.4 L", "3.4 Gas at STP", "CO2", "44.01", "", "");
    T("Molarity|2 M", "3.7 Molarity", "NaCl", "58.44", "", "0.5", "");
    T("Grams|29.22 g", "3.7 Molarity", "NaCl", "", "", "0.25", "2");
    T("M2|1 M", "3.7 Dilution", "6", "50", "", "300");
    T("Energy/photon|3.973E-19 J", "3.12 Photon energy", "500", "", "");
    T("Wavelength|500 nm", "3.12 Photon energy", "", "5.996E14", "");
    T("Absorbance A|0.5", "3.13 Beer-Lambert law", "", "100", "1", "0.005");
    /* ---- Unit 4 ---- */
    T("C3H8 + 5O2 " G_ARROW " 3CO2 + 4H2O", "4.5 Balance an equation", "C3H8+O2>CO2+H2O");
    r = run("4.5 Balance an equation", "KMnO4+HCl>KCl+MnCl2+H2O+Cl2"); has(r, "2KMnO4 + 16HCl " G_ARROW "\n"); has(r, "2KCl + 2MnCl2 + 8H2O + 5Cl2"); has(r, "Cl| 16 = 16");
    T("H| 8 = 8", "4.5 Balance an equation", "C3H8+O2>CO2+H2O");
    T("Use [sto" G_ARROW "] for the arrow", "4.5 Balance an equation", "H2+O2");
    T("grams H2O| = 16.34 g", "4.5 Grams to grams", "C3H8+O2>CO2+H2O", "C3H8", "10", "H2O");
    r = run("4.5 Limiting reactant", "H2+O2>H2O", "5,32", ""); has(r, "Limiting:|O2"); has(r, "Makes H2O| 36.03 g"); has(r, "H2 left| 0.968 g");
    T("Percent yield|90%", "4.5 Limiting reactant", "H2+O2>H2O", "5,32", "32.43");
    T("Percent yield|80 %", "4.5 Percent yield", "8", "10", "");
    T("Titrated M|0.12 M", "4.6 Titration: find M or V", "", "25", "0.1", "30", "");
    T("Mn|+7", "4.9 Oxidation numbers", "KMnO4", ""); T("Cr|+6", "4.9 Oxidation numbers", "Cr2O7", "-2");
    T("O|-1", "4.9 Oxidation numbers", "H2O2", ""); T("N|-3", "4.9 Oxidation numbers", "NH4", "1");
    T("Fe|2.667 (average)", "4.9 Oxidation numbers", "Fe3O4", ""); T("H|-1", "4.9 Oxidation numbers", "CaH2", "");
    r = run("4.9 Oxidation numbers", "Cu2S", ""); has(r, "Cu|+1"); has(r, "S|-2");
    T("S|+6", "4.9 Oxidation numbers", "SO4", "-2"); T("C|+4", "4.9 Oxidation numbers", "NaHCO3", "");
    /* ---- Unit 5 ---- */
    r = run("5.2 Rate law from data", "0.1,0.2,0.1", "0.1,0.1,0.2", "0.005,0.02,0.01"); has(r, "Order in A|2"); has(r, "Order in B|1"); has(r, "k|5\n"); has(r, "rate = k[A]^2[B]");
    r = run("5.2 Rate law from data", "0.1,0.2,0.4", "", "0.01,0.02,0.04"); has(r, "Order in A|1"); has(r, "k units|1/s");
    r = run("5.3 Integrated rate law", "1", "0.0231", "1", "", "0.125"); has(r, "t|90.02"); has(r, "Half-life|30");
    T("[A]t|0.5 M", "5.3 Integrated rate law", "0", "0.01", "1", "50", "");
    T("[A]t|0.5 M", "5.3 Integrated rate law", "2", "0.1", "1", "10", "");
    r = run("5.3 Find order from data", "0,10,20,30", "1,0.5,0.25,0.125"); has(r, "order 1"); has(r, "k|0.06931");
    T("Fraction left|0.125", "5.3 Half-lives", "30", "90", "");
    /* ---- Unit 6 ---- */
    T("q|1358 J", "6.4 Heat: q = mc" G_DELTA "T", "", "50", "4.18", "6.5");
    T(G_DELTA "H rxn|-54.34 kJ/mol", "6.4 Calorimetry: " G_DELTA "H", "50", "4.18", "6.5", "0.025");
    T("Final temp|50 " G_DEG "C", "6.3 Mixing: final temp", "100", "4.18", "80", "100", "4.18", "20");
    T("q|12.02 kJ", "6.5 Phase change heat", "H2O", "36.032", "6.01");
    T(G_DELTA "H|-802 kJ/mol", "6.7 Bond enthalpies", "413,413,413,413,498,498", "799,799,463,463,463,463");
    T("Change|-890.3", "6.8 Products - reactants", "1,2", "-393.5,-285.8", "1,2", "-74.8,0");
    T(G_DELTA "H total|-150 kJ", "6.9 Hess's law", "-100,50", "1,-1");
    /* ---- Unit 7 ---- */
    T("K (or Q)|49.38", "7.4 K or Q from amounts", "0.156", "2", "0.0222,0.0222", "1,1");
    T("shifts right", "7.3 Q vs K", "1", "10"); T("shifts left", "7.3 Q vs K", "100", "10");
    T("New K|0.25", "7.6 Change K", "4", "-1"); T("New K|16", "7.6 Change K", "4", "2");
    T("Kp|41.03", "7.6 Kp and Kc", "1", "", "500", "1");
    r = run("7.7 ICE table", "1,1", "0.1,0.1", "2", "0", "49"); has(r, "x|0.07778 M"); has(r, "product 1|0.1556"); has(r, "reactant 1|0.02222");
    r = run("7.7 ICE table", "1", "0.1", "1,1", "0,0", "1.8E-5"); has(r, "x|0.001333 M"); has(r, "5% rule OK");
    T("Molar solubility|1.342E-5 M", "7.11 Ksp and solubility", "1", "1", "1.8E-10", "", "", "");
    T("Ksp|4E-12", "7.11 Ksp and solubility", "2", "1", "", "1E-4", "", "");
    T("Molar solubility|1.8E-9 M", "7.11 Ksp and solubility", "1", "1", "1.8E-10", "", "0.1", "2");
    T("a precipitate forms", "7.11 Will it precipitate?", "1", "1", "0.001", "0.001", "1.8E-10");
    /* ---- Unit 8 ---- */
    r = run("8.2 pH, pOH, [H3O+], [OH-]", "3", "", "", ""); has(r, "[H3O+]|0.001 M"); has(r, "pOH|11"); has(r, "Acidic");
    T("pH|12", "8.2 pH, pOH, [H3O+], [OH-]", "", "", "", "0.01");
    T("pH|2\n", "8.2 Strong acid or base", "0.01", "", ""); T("pH|12\n", "8.2 Strong acid or base", "", "0.01", "");
    T("pH|2\n", "8.2 Strong acid or base", "0.005", "", "2");
    r = run("8.3 Weak acid or base pH", "1.8E-5", "0.1", ""); has(r, "pH|2.875"); has(r, "% ionized|1.333 %");
    T("pH|11.12", "8.3 Weak acid or base pH", "1.8E-5", "0.1", "2");
    T("Ka|1.8E-5", "8.3 Ka from pH", "0.1", "2.8753", "");
    r = run("8.3 Ka, Kb, pKa, pKb", "1.8E-5", "", "", ""); has(r, "pKa|4.745"); has(r, "Kb|5.556E-10");
    T("pH|4.745", "8.5 Titration pH", "0.1", "25", "1.8E-5", "0.1", "12.5");
    T("pH|8.722", "8.5 Titration pH", "0.1", "25", "1.8E-5", "0.1", "25");
    T("pH|11.96", "8.5 Titration pH", "0.1", "25", "", "0.1", "30");
    T("pH|2.875", "8.5 Titration pH", "0.1", "25", "1.8E-5", "0.1", "0");
    T("Equivalence at|25 mL", "8.5 Titration pH", "0.1", "25", "", "0.1", "10");
    T("pH|4.916", "8.9 Buffer pH", "4.74", "0.3", "0.2", ""); T("[A-]|2\n", "8.9 Buffer pH", "4.74", "", "0.2", "5.74");
    T("pH after|5.108", "8.10 Buffer + strong acid/base", "4.74", "0.2", "0.3", "0.05");
    /* ---- Unit 9 ---- */
    T(G_DELTA "G|-32.7 kJ/mol", "9.3 " G_DELTA "G = " G_DELTA "H - T" G_DELTA "S", "-92", "298", "-199", "");
    r = run("9.3 Favored at what T?", "-92", "-199"); has(r, "Crossover T|462.3 K"); has(r, "BELOW");
    T("Favored at ALL temperatures", "9.3 Favored at what T?", "-50", "20");
    T("K|56.61", "9.5 " G_DELTA "G" G_DEG " and K", "-10", "298", "");
    T(G_DELTA "G" G_DEG "|0 kJ/mol", "9.5 " G_DELTA "G" G_DEG " and K", "", "298", "1");
    r = run("9.9 Cell potential", "0.34", "-0.76", "2"); has(r, "E" G_DEG "cell|1.1 V"); has(r, G_DELTA "G" G_DEG "|-212.3 kJ/mol");
    T("Ecell|1.159 V", "9.10 Nernst equation", "1.1", "2", "0.01", "");
    T("Grams|1.186 g", "9.11 Electrolysis", "Cu", "2", "2", "1800", "");
    T("Time|1800 s", "9.11 Electrolysis", "Cu", "2", "2", "", "1.1856");
    /* ---- Toolbox ---- */
    T("Sig figs|3", "Sig figs: count, round", "0.00450", ""); T("Sig figs|2", "Sig figs: count, round", "1200", "");
    T("Sig figs|4", "Sig figs: count, round", "1.200E3", ""); T("Sig figs|3", "Sig figs: count, round", "100.", "");
    T("Rounded|120000", "Sig figs: count, round", "123456", "2"); T("Rounded|0.0046", "Sig figs: count, round", "0.004567", "2");
    T("atm|1\n", "Pressure units", "", "760", ""); T("K|298.2", "Temperature units", "25", "", "");
    /* ---- every tool runs on empty and junk input without trouble ---- */
    for (int c = 0; c < NCAT; c++)
        for (int i = 0; i < categories[c].n; i++) {
            const Calc *k = &categories[c].calcs[i];
            static const char *junk[] = {"", "0", "-1", "1E99", "((", "Xq2", "1,2,3", "H2O", "C3H8+O2>CO2+H2O"};
            for (int j = 0; j < 9; j++) {
                for (int f = 0; f < k->nin; f++) strcpy(bufs[f], junk[(j + f) % 9]);
                if (calc_inputs(k)) { out.n = 0; out.pos = 0; k->fn(&in, &out); }
            }
        }
    /* ---- content ---- */
    int lines = 0;
    for (int i = 0; i < doc_count; i++) {
        const char *t = docs[i].text;
        for (int j = 0; j < docs[i].nlines; j++) { if (strlen(t) > 40 || !strchr("#|> ", t[0])) { fails++; printf("FAIL doc line: %s\n", t); } t += strlen(t) + 1; lines++; }
    }
    printf("%d checks, %d reference pages (%d lines)\n", checks, doc_count, lines);
    printf(fails ? "\n%d FAILURES\n" : "\nall checks passed\n", fails);
    return fails != 0;
}
