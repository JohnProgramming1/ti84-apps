#include "../src/sym.h"
#include <stdio.h>
#include <string.h>
static void show(const char *what, const char *s, int vars)
{
    char b[300], c[300];
    int n, d, F;
    sym_reset();
    n = sym_parse(s, vars);
    if (n < 0) { printf("%-22s PARSE FAIL\n", s); return; }
    if (!strcmp(what, "d")) { d = sym_simp(sym_diff(n, N_X)); sym_print(d, b, sizeof b); printf("d/dx %-20s = %s\n", s, b); }
    else if (!strcmp(what, "s")) { d = sym_simp(n); sym_print(d, b, sizeof b); printf("simp %-20s = %s\n", s, b); }
    else { d = sym_simp(n); F = sym_integ(d); if (F < 0) strcpy(b, "(none)"); else sym_print(F, b, sizeof b); sym_print(d, c, sizeof c); printf("int  %-20s = %s   [pool ok=%d]\n", s, b, !serr); }
}
int main(void)
{
    const char *D[] = {"x^3-3x", "3x^2+2x+1", "x^2(x+1)", "sin(x)", "sin(x^2)", "x*sin(x)", "e^x", "e^(2x)", "x*e^x", "ln(x)", "ln(x^2+1)",
        "1/x", "\200(x)", "\200(x^2+1)", "x^2/(x^2+1)", "tan(x)", "sec(x)", "arctan(x)", "arcsin(2x)", "2^x", "x^x", "(x+1)^3", "(2x+1)^5",
        "cos(3x)", "log(x)", "x/(x+1)", "(x^2-1)/(x-1)", "\201x^2", "e", "5", "sin(x)cos(x)", "1/(x^2)", "x^(1/3)", "(x^2+1)^(1/2)", "e^(-x^2)", 0};
    const char *I[] = {"x^2", "3x^2+2x+1", "1/x", "sin(x)", "cos(3x)", "e^(2x)", "x*e^(x^2)", "2x*cos(x^2)", "x/(x^2+1)", "1/(1+x^2)", "1/\200(1-x^2)",
        "ln(x)", "x*e^x", "x^2*sin(x)", "sec(x)^2", "sec(x)tan(x)", "tan(x)", "sin(x)^2", "(2x+1)^5", "x(x+1)", "1/(2x+3)", "\200(x)", "x*ln(x)", "e^x*cos(x)", "sin(x)cos(x)", "x^3*e^(2x)", "2^x", 0};
    int i;
    for (i = 0; D[i]; i++) show("d", D[i], V_X);
    for (i = 0; I[i]; i++) show("i", I[i], V_X);
    show("s", "2x+3x", V_X); show("s", "x*x", V_X); show("s", "(2x)^2", V_X); show("s", "(x+1)(x-1)", V_X); show("s", "-(2x+2)/(x+1)", V_X);
    show("s", "\200(8)", 0); show("s", "ln(e)", 0); show("s", "-(3x^2-6y)/(3y^2-6x)", V_X|V_Y); show("s", "x/x", V_X); show("s", "2/4x", V_X);
    return 0;
}
