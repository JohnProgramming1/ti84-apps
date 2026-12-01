/* All calculators live in one translation unit so the category table can size itself. */
#include "out.h"
#include "calcs_old.h"
#include "calcs_k.h"

const Calc calculator_calc = {
    "Calculator", "Type any expression (radians)", "[2nd][^] = " G_PI "   [2nd][ln] = e^(", 1, 0,
    {"Expr"}, {0}, {T_CALC}, f_kcalc};
const Calc graph_calc = {
    "Graph & Trace", "Gold: f(x)   cyan: f'(x)   green: tangent", "Then: arrows trace, + - zoom, enter f'", 3, F_ONENTER | F_GRAPH,
    {"f(x) =", "x min", "x max"}, {0, "-5", "5"}, {T_EXPR, T_CALC, T_CALC}, f_graphmsg};

#define CNT(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const Category categories[NCAT] = {
    {"Derivatives", derivs, CNT(derivs)},
    {"Using Derivatives", usederivs, CNT(usederivs)},
    {"Limits & Continuity", limits, CNT(limits)},
    {"Integrals", integs, CNT(integs)},
    {"Using Integrals", useintegs, CNT(useintegs)},
    {"Differential Equations", diffeq, CNT(diffeq)},
    {"Algebra Toolbox", toolbox, CNT(toolbox)},
};
