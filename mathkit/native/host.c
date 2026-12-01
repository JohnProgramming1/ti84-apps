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
            case 'S': { char n[16]; snprintf(n, sizeof n, "shot%02d", shot++); dump(n); break; }
            default: return ch;
        }
    }
}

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
    int cap = 12 - (3 + c->nin);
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
            if (k->flags & F_UNITCIRCLE) continue;
            #define LIM(s, n, what) if ((s) && strlen(s) > (n)) { fails++; printf("FAIL too long (%s): %s\n", what, s); }
            LIM(k->name, 30, "name") LIM(k->formula, 39, "formula") LIM(k->hint, 39, "hint")
            if (!k->fn || !k->nin || k->nin > MAXF) { fails++; printf("FAIL setup: %s\n", k->name); }
            for (int j = 0; j < k->nin; j++) { LIM(k->in[j], k->type[j] == T_NUM ? 23 : 10, "label") if (!k->in[j]) { fails++; printf("FAIL null label %s\n", k->name); } }
        }
    const char *r;
    /* ---- calculator / expressions ---- */
    T("=|19/12", "Calculator", "3/4+5/6"); T("1 and 7/12", "Calculator", "3/4+5/6");
    T("=|6" G_SQRT "2", "Calculator", G_SQRT "(72)"); T("=|1024", "Calculator", "2^10");
    T("=|-4", "Calculator", "-2^2"); T("=|14", "Calculator", "2(3+4)"); T("=|3", "Calculator", "(1+2");
    T("=|0.3", "Calculator", ".1+.2"); T("=|undef", "Calculator", "1/0"); T("=|0.125", "Calculator", "2^-3");
    T("=|7", "Calculator", "1+2*3"); T("=|2", "Calculator", "8/2/2"); T("=|512", "Calculator", "2^3^2");
    T("<incomplete>", "Calculator", "2+"); T("<incomplete>", "Calculator", "2x"); T("<incomplete>", "Calculator", "3)");
    T("=|1234567.891", "Calculator", "1234567.891"); T("=|1E12", "Calculator", "10^12"); T("=|3", "Calculator", G_SQRT "(9)");
    /* ---- algebra ---- */
    T("x|4\n", "Solve an equation", "2x+3", "11");
    r = run("Solve an equation", "x^2", "x+6"); has(r, "x|-2\n"); has(r, "x|3\n");
    T("No solution", "Solve an equation", "x^2+1", "0"); T("identity", "Solve an equation", "2(x+1)", "2x+2");
    T("No solution", "Solve an equation", "1/x", "0"); T("= 7/3", "Solve an equation", "3x", "7");
    r = run("Solve an equation", "x^3-2x", "0"); has(r, "-1.414213562"); has(r, "x|0\n"); has(r, "x|1.414213562");
    T("x|3\n", "Solve an equation", "x^2-6x+9", "0"); T("x|2.5 = 5/2", "Solve an equation", "(x+1)/(x-1)", "7/3");
    T("x|4\n", "Solve an equation", G_SQRT "(x)", "2");
    r = run("Quadratic solver", "1", "-5", "6");
    has(r, "Discriminant|1\n"); has(r, "x|3, 2\n"); has(r, "Vertex|(5/2, -1/4)"); has(r, "(x - 5/2)" G_SQ " - 1/4"); has(r, "Factored|(x - 2)(x - 3)");
    r = run("Quadratic solver", "1", "2", "5"); has(r, "Discriminant|-16"); has(r, "x|-1 " G_PM " 2i\n"); has(r, "-1 " G_PM " 2i");
    T("x|1 " G_PM " " G_SQRT "5\n", "Quadratic solver", "1", "-2", "-4");
    T("x|(-2 " G_PM " " G_SQRT "10)/2\n", "Quadratic solver", "2", "4", "-3");
    T("x|" G_PM G_SQRT "2\n", "Quadratic solver", "1", "0", "-2"); T("x|3\n", "Quadratic solver", "1", "-6", "9");
    T("x|(-1 " G_PM " i" G_SQRT "3)/2", "Quadratic solver", "1", "1", "1");
    T("Factored|(2x - 1)(3x + 2)", "Quadratic solver", "6", "1", "-2"); T("does not factor", "Quadratic solver", "1", "0", "1");
    T("x|1/2, -2/3", "Quadratic solver", "6", "1", "-2"); T("not a quadratic", "Quadratic solver", "0", "2", "4");
    T("=|(x - 2)(x - 3)", "Factor a polynomial", "1,-5,6"); T("=|2(x - 4)", "Factor a polynomial", "2,-8");
    T("=|(x - 1)(x + 1)", "Factor a polynomial", "1,0,-1"); T("=|(x - 2)(x" G_SQ " + 2x + 4)", "Factor a polynomial", "1,0,0,-8");
    r = run("Factor a polynomial", "1,0,0,0,4"); has(r, "(x" G_SQ " - 2x + 2)"); has(r, "(x" G_SQ " + 2x + 2)");
    T("=|(x - 1)" G_SQ "\n", "Factor a polynomial", "1,-2,1"); T("Does not factor", "Factor a polynomial", "1,0,1");
    T("=|3(x + 1)" G_SQ, "Factor a polynomial", "3,6,3"); T("=|(x - 1)" G_CUBE, "Factor a polynomial", "1,-3,3,-1");
    T("=|-(x - 2)(x + 2)", "Factor a polynomial", "-1,0,4"); T("=|x" G_SQ "\n", "Factor a polynomial", "1,0,0"); T("=|2x\n", "Factor a polynomial", "2,0");
    T("Real zeros|2, 3", "Factor a polynomial", "1,-5,6"); T("=|x(x - 1)(x + 1)", "Factor a polynomial", "1,0,-1,0");
    r = run("Factor a polynomial", "1,-10,35,-50,24"); has(r, "(x - 1)"); has(r, "(x - 2)"); has(r, "(x - 3)"); has(r, "(x - 4)");
    r = run("Factor a polynomial", "4,0,-9"); has(r, "(2x - 3)(2x + 3)");
    T("Needs whole-number", "Factor a polynomial", "1.5,2");
    T("Product|x" G_SQ " - x - 6", "Multiply polynomials", "1,2", "1,-3");
    r = run("Divide polynomials", "1,-5,6", "1,-2"); has(r, "Quotient|x - 3"); has(r, "Remainder|0"); has(r, "factor");
    r = run("Divide polynomials", "1,0,0,1", "1,1,1"); has(r, "Quotient|x - 1"); has(r, "Remainder|2\n");
    T("Quotient|(1/2)x + 3/4", "Divide polynomials", "2,3", "4"); T("Cannot divide", "Divide polynomials", "1,2", "0");
    r = run("Divide polynomials", "1", "1,0"); has(r, "Quotient|0"); has(r, "Remainder|1");
    r = run("System of 2 equations", "2", "3", "8", "1", "-1", "-1"); has(r, "x|1\n"); has(r, "y|2\n");
    T("No solution", "System of 2 equations", "1", "1", "1", "1", "1", "2"); T("Infinitely", "System of 2 equations", "1", "1", "1", "2", "2", "2");
    T("Exact|6" G_SQRT "2", "Simplify a radical", "72", "2"); T("Exact|3 " G_DOT " [3]" G_SQRT "2", "Simplify a radical", "54", "3");
    T("Exact|-2\n", "Simplify a radical", "-8", "3"); T("Exact|2i" G_SQRT "3", "Simplify a radical", "-12", "2"); T("Exact|7\n", "Simplify a radical", "49", "2");
    T("f(x)|11", "Evaluate f(x)", "x^2+2", "3");
    r = run("Table of values", "2x+1", "0", "1"); has(r, "x = 0|1\n"); has(r, "x = 5|11\n");
    /* ---- lines ---- */
    r = run("Line through two points", "1", "2", "3", "8");
    has(r, "Slope|3\n"); has(r, "Equation|y = 3x - 1"); has(r, "Standard|3x - y = 1"); has(r, "Distance|2" G_SQRT "10 = 6.32455532"); has(r, "Midpoint|(2, 5)");
    T("Distance|5\n", "Line through two points", "0", "0", "3", "4"); T("Equation|x = 2", "Line through two points", "2", "1", "2", "5");
    T("Equation|y = (2/3)x + 1", "Line through two points", "0", "1", "3", "3"); T("Equation|y = 4\n", "Line through two points", "0", "4", "3", "4");
    r = run("Point and slope", "2", "3", "-1"); has(r, "y = -x + 5"); has(r, "x-intercept|5");
    r = run("Where two lines cross", "2", "1", "-1", "7"); has(r, "x|2\n"); has(r, "y|5\n");
    T("perpendicular", "Where two lines cross", "2", "0", "-1/2", "5"); T("Parallel", "Where two lines cross", "2", "0", "2", "5");
    r = run("Parallel and perpendicular", "2", "1", "1"); has(r, "Parallel|y = 2x - 1"); has(r, "Perpendicular|y = (-1/2)x + 3/2");
    /* ---- sequences ---- */
    r = run("Arithmetic sequence", "3", "4", "10"); has(r, "Term a(n)|39"); has(r, "Sum S(n)|210"); has(r, "a(n) = 4n - 1"); has(r, "3, 7, 11, 15, 19");
    r = run("Arithmetic: from 2 terms", "3", "11", "7", "27"); has(r, "Difference d|4"); has(r, "First term|3");
    r = run("Geometric sequence", "2", "3", "5"); has(r, "Term a(n)|162"); has(r, "Sum S(n)|242"); has(r, "a(n) = 2(3)^(n-1)"); has(r, "diverges"); has(r, "2, 6, 18, 54, 162");
    r = run("Geometric sequence", "8", "1/2", "4"); has(r, "Term a(n)|1\n"); has(r, "Sum S(n)|15"); has(r, "Infinite sum|16");
    r = run("Geometric: from 2 terms", "2", "6", "5", "162"); has(r, "Ratio r|3\n"); has(r, "First term|2\n");
    r = run("Recursive sequence", "1", "2", "1", "5"); has(r, "1, 3, 7, 15, 31"); has(r, "Term a(n)|31"); has(r, "Sum S(n)|57");
    r = run("Recursive sequence", "5", "1", "3", "2"); has(r, "5, 8, 11, 14, 17"); has(r, "Term a(n)|8"); has(r, "Sum S(n)|13");
    r = run("Identify a pattern", "2,5,8,11"); has(r, "arithmetic"); has(r, "a(n) = 3n - 1"); has(r, "14, 17, 20");
    r = run("Identify a pattern", "3,6,12,24"); has(r, "geometric"); has(r, "48, 96, 192");
    r = run("Identify a pattern", "1,4,9,16"); has(r, "quadratic"); has(r, "a(n) = n" G_SQ "\n"); has(r, "25, 36, 49");
    r = run("Identify a pattern", "1,1,2,3,5"); has(r, "adds the last 2 terms"); has(r, "8, 13, 21");
    T("Not arithmetic", "Identify a pattern", "1,2,4,7,12,30");
    T("Sum|385", "Sigma sum", "x^2", "1", "10"); T("Terms added|10", "Sigma sum", "x^2", "1", "10");
    /* ---- rational ---- */
    r = run("Simplify", "1,0,-4", "1,-5,6"); has(r, "(x + 2)"); has(r, "(x - 3)"); has(r, "Cancelled|(x - 2)"); has(r, "x " G_NE "|2, 3"); has(r, "---");
    r = run("Simplify", "2,2", "4,4"); has(r, "1"); has(r, "2");
    r = run("Simplify", "1,2,1", "1,1"); has(r, "=|(x + 1)"); has(r, "x " G_NE "|-1");
    T("No common factors", "Simplify", "1,1", "1,2"); T("cannot be 0", "Simplify", "1,1", "0");
    r = run("Asymptotes and holes", "1,0,-4", "1,-5,6");
    has(r, "Holes|(2, -4)"); has(r, "Vertical|x = 3"); has(r, "Horizontal|y = 1"); has(r, "x-intercepts|-2"); has(r, "y-intercept|-2/3");
    r = run("Asymptotes and holes", "1,0,0", "1,-1"); has(r, "Slant|y = x + 1"); has(r, "Holes|none"); has(r, "Vertical|x = 1");
    r = run("Asymptotes and holes", "1", "1,0,1"); has(r, "Vertical|none"); has(r, "Horizontal|y = 0");
    r = run("Add two fractions", "1", "1,0", "1", "1,1"); has(r, "2x + 1"); has(r, "x(x + 1)"); has(r, "x " G_NE "|0, -1");
    r = run("Subtract two fractions", "1", "1,-1", "1", "1,1"); has(r, "  2"); has(r, "(x - 1)(x + 1)");
    r = run("Multiply two fractions", "1,1", "1,2", "1,2", "1,3"); has(r, "x + 1"); has(r, "x + 3"); hasnt(r, "x + 2)\n");
    r = run("Divide two fractions", "1,1", "1,2", "1,1", "1,3"); has(r, "x + 3"); has(r, "x + 2"); has(r, "x " G_NE "|-2, -3, -1");
    T("Together|2\n", "Work problem", "6", "3", ""); T("Worker A alone|6", "Work problem", "", "3", "2"); T("exactly one", "Work problem", "6", "3", "2");
    T("Distance|150", "Distance = rate x time", "", "60", "2.5"); T("Time|2.5", "Distance = rate x time", "150", "60", "");
    /* ---- triangles and trig ---- */
    r = run("Pythagorean theorem", "3", "4", ""); has(r, "c|5\n"); has(r, "Area|6"); has(r, "Perimeter|12");
    T("c|" G_SQRT "2 = 1.414213562", "Pythagorean theorem", "1", "1", ""); T("a|5\n", "Pythagorean theorem", "", "12", "13");
    T("Yes", "Pythagorean theorem", "3", "4", "5"); T("No:", "Pythagorean theorem", "3", "4", "6"); T("longest", "Pythagorean theorem", "", "5", "4");
    r = run("Triangle from 3 sides", "3", "4", "5"); has(r, "scalene, right"); has(r, "Area|6"); has(r, "Angle C|90");
    T("cannot make", "Triangle from 3 sides", "1", "2", "5"); T("equilateral, acute", "Triangle from 3 sides", "2", "2", "2");
    r = run("Trig values", "30"); has(r, "sin|0.5 = 1/2"); has(r, "cos|0.8660254038 = " G_SQRT "3/2"); has(r, "tan|0.5773502692 = " G_SQRT "3/3"); has(r, "csc|2\n");
    r = run("Trig values", "90"); has(r, "tan|undefined"); has(r, "sin|1\n"); has(r, "cos|0\n");
    r = run("Trig values", "225"); has(r, "sin|-0.7071067812 = -" G_SQRT "2/2"); has(r, "tan|1\n");
    r = run("Trig values", "-30"); has(r, "sin|-0.5 = -1/2");
    r = run("Degrees to radians", "120"); has(r, "In " G_PI "|2" G_PI "/3"); has(r, "Reference|60"); has(r, "Quadrant|II\n"); has(r, "Radians|2.094395102");
    T("Degrees|120" G_DEG, "Radians to degrees", "", "2/3"); T("Degrees|180" G_DEG, "Radians to degrees", "3.14159265358979", "");
    r = run("Arc length and sector", "6", "60"); has(r, "arc 2" G_PI); has(r, "area 6" G_PI);
    for (int i = 0; i < 16; i++) { char t[24]; real v; uc_exact(i, 0, t); (void)v; if (uc_index(uc_deg[i]) != i) { fails++; printf("FAIL uc_index\n"); } }
    { char t[24]; uc_exact(7, 1, t); checks++; if (strcmp(t, "-" G_SQRT "3/2")) { fails++; printf("FAIL cos150 %s\n", t); }
      uc_exact(11, 2, t); checks++; if (strcmp(t, G_SQRT "3")) { fails++; printf("FAIL tan240 %s\n", t); }
      uc_exact(13, 0, t); checks++; if (strcmp(t, "-" G_SQRT "3/2")) { fails++; printf("FAIL sin300 %s\n", t); }
      uc_exact(12, 4, t); checks++; if (strcmp(t, "undefined")) { fails++; printf("FAIL sec270 %s\n", t); } }
    /* ---- statistics ---- */
    r = run("One-variable statistics", "2,4,4,4,5,5,7,9");
    has(r, "Count, sum|8, 40"); has(r, "Mean|5\n"); has(r, "Median|4.5"); has(r, "MAD|1.5"); has(r, "SD (population)|2\n"); has(r, "SD (sample)|2.138089935"); has(r, "Range|7");
    r = run("Five-number summary", "1,2,3,4,5,6,7,8"); has(r, "Q1|2.5"); has(r, "Median|4.5"); has(r, "Q3|6.5"); has(r, "IQR|4");
    r = run("Five-number summary", "7,1,3,5,9"); has(r, "Q1|2\n"); has(r, "Median|5"); has(r, "Q3|8\n");
    r = run("Line of best fit", "1,2,3", "2,4,6"); has(r, "Slope|2\n"); has(r, "y = 2x\n"); has(r, "r|1\n");
    T("same count", "Line of best fit", "1,2,3", "2,4");
    /* ---- numbers and money ---- */
    T("Simplified|2/3", "Fraction tools", "12", "18"); T("Mixed|3 and 1/2", "Fraction tools", "7", "2"); T("Percent|75%", "Fraction tools", "3", "4");
    T("Fraction|3/8", "Decimal to fraction", ".375"); T("Fraction|1/3", "Decimal to fraction", "0.33333333333");
    r = run("GCF and LCM", "12,18,24"); has(r, "GCF|6"); has(r, "LCM|72");
    T("=|2" G_CUBE " " G_DOT " 3" G_SQ " " G_DOT " 5", "Prime factorization", "360"); T("prime", "Prime factorization", "97");
    T("Factors|24 in all", "Prime factorization", "360"); T("=|999999937\n", "Prime factorization", "999999937");
    T("Change|50% increase", "Percent change", "50", "75"); T("Answer|30", "Percent of a number", "15", "200");
    r = run("Compound interest", "1000", "5", "12", "10"); has(r, "Final amount|1647.01"); has(r, "Interest|647.01"); has(r, "If continuous|1648.72");
    T("Interest|150", "Simple interest", "1000", "5", "3"); T("Doubling time|13.89", "Time to reach a goal", "1000", "2000", "5", "12");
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
