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
            case 'Z': return K_SIN;
            case 'K': return K_COS;
            case 'J': return K_LN;
            case 'H': return K_EXP;
            case 'P': return K_PI;
            case 'G': return K_VIEW;
            case 'Y': return 'y';
            case 'A': return K_ASIN;
            case 'S': { char n[16]; snprintf(n, sizeof n, "shot%02d", shot++); dump(n); break; }
            default: return ch;
        }
    }
}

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
    int cap = (c->flags & F_ONENTER) ? OUTL : 12 - (3 + c->nin);
    if (out.n > cap) { printf("FAIL %s: %d result lines but room for %d\n", name, out.n, cap); fails++; }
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
            LIM(k->name, 33, "name") LIM(k->formula, 39, "formula") LIM(k->hint, 39, "hint")
            if (!k->fn || !k->nin || k->nin > MAXF) { fails++; printf("FAIL setup: %s\n", k->name); }
            for (int j = 0; j < k->nin; j++) { LIM(k->in[j], k->type[j] == T_NUM ? 23 : 10, "label") if (!k->in[j]) { fails++; printf("FAIL null label %s\n", k->name); } }
        }
    const char *r;
    kit_dig = 6;
    /* ---- Derivatives ---- */
    r = run("Derivative", "x^3-3x", ""); has(r, "f'(x) = 3x" G_SQ " - 3\n");
    r = run("Derivative", "x^3-3x", "2"); has(r, "f(2)|2\n"); has(r, "f'(2)|9\n");
    T("f'(x) = 2x" G_DOT "cos(x" G_SQ ")", "Derivative", "sin(x^2)", "");
    T("f'(x) = e^x + x" G_DOT "e^x", "Derivative", "xe^x", "");
    T("f'(x) = 2x/(x" G_SQ " + 1)", "Derivative", "ln(x^2+1)", "");
    T("f'(x) = 1/(2" G_SQRT "(x))", "Derivative", G_SQRT "(x)", "");
    T("f'(x) = sec(x)" G_SQ, "Derivative", "tan(x)", "");
    T("f'(x) = 1/(x" G_SQ " + 1)", "Derivative", "arctan(x)", "");
    T("f'(x) = 1/(x + 1)" G_SQ, "Derivative", "x/(x+1)", "");
    r = run("Derivative", "sin(x)", G_PI "/3"); has(r, "f(" G_PI "/3)|0.866025 = " G_SQRT "3/2"); has(r, "f'(" G_PI "/3)|0.5 = 1/2");
    r = run("Higher derivatives", "x^4", "1"); has(r, "f'(x) = 4x" G_CUBE); has(r, "f''(x) = 12x" G_SQ); has(r, "f'''(x) = 24x\n"); has(r, "f''(1)|12");
    r = run("Higher derivatives", "e^(2x)", ""); has(r, "f''(x) = 4e^(2x)"); has(r, "f'''(x) = 8e^(2x)");
    r = run("Tangent and normal line", "x^2", "3"); has(r, "Point|(3, 9)"); has(r, "Slope f'(a)|6\n"); has(r, "Tangent|y = 6x - 9"); has(r, "Normal|y = (-1/6)x + 19/2");
    r = run("Tangent and normal line", "x^2", "0"); has(r, "Normal|x = 0");
    r = run("Tangent and normal line", "ln(x)", "1"); has(r, "Tangent|y = x - 1");
    r = run("Implicit differentiation", "x^2+y^2", "25", "3", "4"); has(r, "dy/dx = -x/y"); has(r, "Slope there|-0.75 = -3/4"); has(r, "Tangent|y = (-3/4)x + 25/4");
    r = run("Implicit differentiation", "x^3+y^3", "6xy", "3", "3"); has(r, "dy/dx = -(x" G_SQ " - 2y)/(y" G_SQ " - 2x)"); has(r, "Slope there|-1\n");
    r = run("Implicit differentiation", "x^2+y^2", "25", "1", "1"); has(r, "not on the curve");
    r = run("Implicit differentiation", "xy", "1", "", ""); has(r, "dy/dx = -y/x");
    r = run("Derivative of an inverse", "x^3+x", "10"); has(r, "a, f(a)=10|2\n"); has(r, "f'(a)|13"); has(r, "(f^-1)'(10)|0.0769231 = 1/13");
    r = run("Estimate f'(c) from a table", "0,2,4,6", "1,5,13,25", "4"); has(r, "Centered|5\n"); has(r, "From the left|4\n"); has(r, "From the right|6\n");
    T("f'(c) " G_APX "|4\n", "Estimate f'(c) from a table", "0,2,4,6", "1,5,13,25", "3");
    /* ---- Using derivatives ---- */
    r = run("Increasing, decreasing, extrema", "x^3-3x", "", "");
    has(r, "f'(x) = 3x" G_SQ " - 3"); has(r, "x = -1|rel max, f = 2"); has(r, "x = 1|rel min, f = -2");
    has(r, "Increasing: (-10, -1), (1, 10)"); has(r, "Decreasing: (-1, 1)"); has(r, "Abs max|970 at x = 10"); has(r, "Abs min|-970 at x = -10");
    r = run("Increasing, decreasing, extrema", "x^3", "-2", "2"); has(r, "x = 0|no change"); has(r, "Increasing: (-2, 2)"); has(r, "Decreasing: nowhere");
    r = run("Increasing, decreasing, extrema", "x^2", "-1", "2"); has(r, "x = 0|rel min, f = 0"); has(r, "Abs max|4 at x = 2"); has(r, "Abs min|0 at x = 0");
    r = run("Increasing, decreasing, extrema", "abs(x)", "-1", "1"); has(r, "x = 0|rel min"); has(r, "(f' undef)");
    r = run("Increasing, decreasing, extrema", "1/x", "-2", "2"); has(r, "No critical points"); has(r, "Decreasing: (-2, 0), (0, 2)"); has(r, "f undefined in");
    r = run("Increasing, decreasing, extrema", "sin(x)", "0", "2" G_PI); has(r, "x = " G_PI "/2|rel max, f = 1"); has(r, "x = 3" G_PI "/2|rel min, f = -1");
    r = run("Concavity and inflection", "x^3-3x", "", ""); has(r, "f''(x) = 6x\n"); has(r, "x = 0|inflection, f = 0"); has(r, "Concave up: (0, 10)"); has(r, "Concave down: (-10, 0)");
    r = run("Concavity and inflection", "x^4", "", ""); has(r, "No inflection"); has(r, "Concave up: (-10, 10)");
    r = run("Mean Value Theorem", "x^2", "0", "2"); has(r, "Secant slope|2\n"); has(r, "c =|1\n");
    r = run("Mean Value Theorem", "x^3", "-2", "2"); has(r, "Secant slope|4\n"); has(r, "c =|-2" G_SQRT "3/3, 2" G_SQRT "3/3");
    T("Rolle", "Mean Value Theorem", "sin(x)", "0", G_PI);
    T("MVT may fail", "Mean Value Theorem", "abs(x)", "-1", "2");
    r = run("Linear approximation", G_SQRT "(x)", "4", "4.1"); has(r, "L(x) = (1/4)x + 1"); has(r, "L(x)|2.025 = 81/40"); has(r, "Actual f(x)|2.02485"); has(r, "overestimates");
    r = run("Newton's method", "x^2-2", "1", "4"); has(r, "x1|1.5\n"); has(r, "x2|1.416666667"); has(r, "x4|1.414213562");
    r = run("Motion from position", "t^3-6t^2+9t", "2", "4");
    has(r, "v(t) = 3t" G_SQ " - 12t + 9"); has(r, "a(t) = 6t - 12"); has(r, "s(2)|2\n"); has(r, "v(2)|-3\n"); has(r, "a(2)|0\n");
    has(r, "Turns at t =|1, 3"); has(r, "Distance 0 to T|12\n"); has(r, "Displacement|4\n");
    T("Speeding up", "Motion from position", "t^3-6t^2+9t", "4", ""); T("Slowing down", "Motion from position", "t^3-6t^2+9t", "2.5", "");
    /* ---- Limits ---- */
    r = run("Limit as x " G_ARROW " a", "sin(x)/x", "0"); has(r, "Limit|1\n"); has(r, "f(a)|undefined"); has(r, "Removable");
    r = run("Limit as x " G_ARROW " a", "(x^2-4)/(x-2)", "2"); has(r, "Limit|4\n"); has(r, "Removable");
    r = run("Limit as x " G_ARROW " a", "1/x", "0"); has(r, "From the left|-" G_INF); has(r, "From the right|" G_INF); has(r, "Limit|does not exist"); has(r, "Infinite");
    r = run("Limit as x " G_ARROW " a", "abs(x)/x", "0"); has(r, "From the left|-1\n"); has(r, "From the right|1\n"); has(r, "Jump");
    r = run("Limit as x " G_ARROW " a", "x^2", "3"); has(r, "Limit|9\n"); has(r, "Continuous");
    T("Limit|0.5 = 1/2", "Limit as x " G_ARROW " a", "(1-cos(x))/x^2", "0");
    T("Limit|1\n", "Limit as x " G_ARROW " a", "(e^x-1)/x", "0");
    T("Limit|2.71828 = e", "Limit as x " G_ARROW " a", "(1+x)^(1/x)", "0");
    T("does not settle", "Limit as x " G_ARROW " a", "sin(1/x)", "0");
    T("Limit|" G_INF, "Limit as x " G_ARROW " a", "1/x^2", "0");
    r = run("Limit at infinity", "(2x^2+1)/(x^2-3)"); has(r, "lim x" G_ARROW G_INF "|2\n"); has(r, "lim x" G_ARROW "-" G_INF "|2\n"); has(r, "Horiz. asym.|y = 2\n");
    r = run("Limit at infinity", "e^x"); has(r, "lim x" G_ARROW G_INF "|" G_INF); has(r, "lim x" G_ARROW "-" G_INF "|0\n");
    r = run("Limit at infinity", "arctan(x)"); has(r, "|1.5708 = " G_PI "/2"); has(r, "y = " G_PI "/2, y = -" G_PI "/2");
    T("does not exist", "Limit at infinity", "sin(x)"); T("lim x" G_ARROW G_INF "|0\n", "Limit at infinity", "ln(x)/x");
    r = run("L'Hopital's rule", "sin(x)", "x", "0"); has(r, "0/0"); has(r, "f'(x) = cos(x)"); has(r, "g'(x) = 1"); has(r, "Limit of f/g|1\n");
    r = run("L'Hopital's rule", "1-cos(x)", "x^2", "0"); has(r, "f''(x) = cos(x)"); has(r, "Limit of f/g|0.5 = 1/2");
    r = run("L'Hopital's rule", "x^2", "e^x", ""); has(r, G_INF "/" G_INF); has(r, "Limit of f/g|0\n");
    T("no L'Hopital", "L'Hopital's rule", "x+1", "x", "1");
    r = run("Intermediate Value Thm", "x^3-x", "1", "2", "3"); has(r, "IVT applies"); has(r, "c =|1.6717");
    /* ---- Integrals ---- */
    T("F(x) = x" G_CUBE "/3 + C", "Antiderivative", "x^2");
    T("F(x) = sin(x" G_SQ ") + C", "Antiderivative", "2xcos(x^2)");
    T("F(x) = e^(x" G_SQ ")/2 + C", "Antiderivative", "xe^(x^2)");
    T("F(x) = ln(|x" G_SQ " + 1|)/2 + C", "Antiderivative", "x/(x^2+1)");
    T("F(x) = x" G_DOT "e^x - e^x + C", "Antiderivative", "xe^x");
    T("F(x) = arctan(x) + C", "Antiderivative", "1/(1+x^2)");
    T("F(x) = x" G_DOT "ln(x) - x + C", "Antiderivative", "ln(x)");
    T("F(x) = -cos(x) + C", "Antiderivative", "sin(x)");
    T("F(x) = ln(|x|) + C", "Antiderivative", "1/x");
    T("No antiderivative", "Antiderivative", "e^(x^2)");
    r = run("Definite integral", "x^2", "0", "3"); has(r, "Integral|9\n"); has(r, "F(x) = x" G_CUBE "/3");
    r = run("Definite integral", "sin(x)", "0", G_PI); has(r, "Integral|2\n");
    r = run("Definite integral", "sin(x)", "0", "2" G_PI); has(r, "Integral|0\n"); has(r, "Total area|4\n");
    T("Integral|0.785398 = " G_PI "/4", "Definite integral", "1/(1+x^2)", "0", "1");
    T("Integral|0.693147 = ln(2)", "Definite integral", "1/x", "1", "2");
    T("Integral|0.746824", "Definite integral", "e^(-x^2)", "0", "1");
    r = run("Riemann sums", "x^2", "0", "2", "4"); has(r, "Left sum|1.75 = 7/4"); has(r, "Right sum|3.75 = 15/4"); has(r, "Midpoint sum|2.625 = 21/8"); has(r, "Trapezoid|2.75 = 11/4"); has(r, "Exact|2.66667 = 8/3");
    T("d/dx = 2x" G_DOT "cos(x" G_SQ ")", "Derivative of an integral", "cos(t)", "x^2", "");
    T("d/dx = 3x" G_SQ G_DOT "sin(x" G_CUBE ") - sin(x)", "Derivative of an integral", "sin(t)", "x^3", "x");
    T("d/dx = 2x" G_DOT "e^(x" G_SQ ")", "Derivative of an integral", "e^t", "x^2", "");
    r = run("Riemann sums from a table", "0,2,5,6", "4,6,10,12"); has(r, "Left sum|36\n"); has(r, "Right sum|54\n"); has(r, "Trapezoid|45\n");
    /* ---- Using integrals ---- */
    r = run("Area between curves", "x", "x^2", "", ""); has(r, "Meet at x =|0, 1"); has(r, "Area|0.166667 = 1/6"); has(r, "Top: f");
    r = run("Area between curves", "x^3", "x", "", ""); has(r, "Meet at x =|-1, 0, 1"); has(r, "Area|0.5 = 1/2"); has(r, "cross");
    r = run("Area between curves", "x^2", "0", "0", "3"); has(r, "Area|9\n");
    r = run("Volume: disk or washer", G_SQRT "(x)", "0", "0", "4", "0"); has(r, "Volume|25.1327 = 8" G_PI);
    r = run("Volume: disk or washer", "x", "x^2", "0", "1", "0"); has(r, "Volume|0.418879 = 2" G_PI "/15");
    r = run("Volume: disk or washer", "2", "x^2", "0", G_SQRT "(2)", "2"); has(r, "Volume|");
    r = run("Volume: cross sections", G_SQRT "(x)", "0", "0", "4", "1"); has(r, "Volume|8\n"); has(r, "squares");
    r = run("Volume: cross sections", "1", "0", "0", "2", "2"); has(r, "Volume|0.785398 = " G_PI "/4");
    r = run("Average value", "x^2", "0", "3"); has(r, "Average value|3\n"); has(r, "c =|" G_SQRT "3\n");
    r = run("Motion from velocity", "t^2-4", "0", "3", "1"); has(r, "a(t) = 2t"); has(r, "Displacement|-3\n"); has(r, "Total distance|7.66667 = 23/3"); has(r, "Position at end|-2\n"); has(r, "Turns at t =|2\n");
    r = run("Arc length", "x^(3/2)", "0", "4"); has(r, "Arc length|9.07342");
    /* ---- Differential equations ---- */
    r = run("Euler's method", "x+y", "0", "1", "0.1", "2"); has(r, "x = 0.1|y " G_APX " 1.1\n"); has(r, "x = 0.2|y " G_APX " 1.22\n");
    r = run("Slope field values", "x-y", "-1,0,1", "-1,0,1"); has(r, "1:"); has(r, "-1:");
    r = run("Exponential model", "0", "100", "3", "800", "5"); has(r, "k|0.693147 = ln(2)"); has(r, "Doubling time|1\n"); has(r, "y(5)|3200");
    /* ---- calculator ---- */
    T("=|0.785398 = " G_PI "/4", "Calculator", "arctan(1)"); T("=|7.38906", "Calculator", "e^2"); T("=|1.41421 = " G_SQRT "2", "Calculator", G_SQRT "(2)");
    T("=|1\n", "Calculator", "sin(" G_PI "/2)"); T("=|0.693147 = ln(2)", "Calculator", "ln(2)"); T("Mixed|1 and 7/12", "Calculator", "3/4+5/6");
    r = run("Solve an equation", "x^2", "x+6"); has(r, "x|-2\n"); has(r, "x|3\n");
    T("x|0.739085", "Solve an equation", "cos(x)", "x");
    kit_dig = 10; T("f'(2)|9\n", "Derivative", "x^3-3x", "2"); T("Integral|0.7468241328", "Definite integral", "e^(-x^2)", "0", "1"); kit_dig = 6;
    /* ---- content ---- */
    int lines = 0;
    for (int i = 0; i < doc_count; i++) {
        const char *t = docs[i].text;
        for (int j = 0; j < docs[i].nlines; j++) { if (strlen(t) > 40 || !strchr("#|> ", t[0])) { fails++; printf("FAIL doc line: %s\n", t); } t += strlen(t) + 1; lines++; }
    }
    /* stack guard: with it forced on, every tool must still finish without crashing */
    {
        extern int host_lowstack;
        host_lowstack = 1;
        for (int c = 0; c < NCAT; c++)
            for (int i = 0; i < categories[c].n; i++) {
                const Calc *k = &categories[c].calcs[i];
                for (int j = 0; j < k->nin; j++) strcpy(bufs[j], k->type[j] == T_LIST ? "1,2,3" : k->type[j] == T_EXPRT ? "sin(t)+t^2" : (k->type[j] == T_EXPR || k->type[j] == T_EXPRY) ? "sin(x)+x^2" : j == 2 ? "2" : "1");
                if (calc_inputs(k)) { out.n = 0; out.pos = 0; k->fn(&in, &out); }
            }
        host_lowstack = 0; checks++;
    }
    printf("%d checks, %d reference pages (%d lines)\n", checks, doc_count, lines);
    printf(fails ? "\n%d FAILURES\n" : "\nall checks passed\n", fails);
    return fails != 0;
}
