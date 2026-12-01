/* TI-84 Plus CE entry point and key reading. Everything else is in app.c. */
#include "kit.h"
#include <ti/getcsc.h>
#include <ti/vars.h>

/* The chosen theme is kept in a tiny AppVar so it survives leaving the app. */
#define CFG_NAME "KIRKCFG"
#define CFG_SIZE 5

int plat_load(unsigned char *set)
{
    var_t *v = os_GetAppVarData(CFG_NAME, 0);
    if (!v || v->size != CFG_SIZE || v->data[0] != 1) return 0;
    set[0] = v->data[1]; set[1] = v->data[2]; set[2] = v->data[3]; set[3] = v->data[4];
    return 1;
}

void plat_save(const unsigned char *set)
{
    int archived = 0;
    var_t *v = os_GetAppVarData(CFG_NAME, &archived);
    if (v && (archived || v->size != CFG_SIZE)) return;   /* cannot write there: leave it alone */
    if (!v) v = os_CreateAppVar(CFG_NAME, CFG_SIZE);
    if (!v) return;
    v->data[0] = 1; v->data[1] = set[0]; v->data[2] = set[1]; v->data[3] = set[2]; v->data[4] = set[3];
}

int plat_key(void)
{
    static int second, alpha;
    for (;;) {
        uint8_t k = os_GetCSC();
        if (!k) continue;
        if (k == sk_2nd) { second = !second; alpha = 0; continue; }
        if (k == sk_Alpha) { alpha = !alpha; second = 0; continue; }
        if (second) {
            second = 0;
            switch (k) {
                case sk_Sin: return K_ASIN;
                case sk_Cos: return K_ACOS;
                case sk_Tan: return K_ATAN;
                case sk_Ln: return K_EXP;
                case sk_Log: return K_TENX;
                case sk_Power: return K_PI;
                case sk_Div: return K_E;
                case sk_Square: return K_SQRT;
                case sk_Mode: return K_QUIT;
                default: break;
            }
        }
        if (alpha) {
            alpha = 0;
            if (k == sk_1) return 'y';
        }
        switch (k) {
            case sk_Up: return K_UP;
            case sk_Down: return K_DOWN;
            case sk_Left: return K_LEFT;
            case sk_Right: return K_RIGHT;
            case sk_Enter: return K_ENTER;
            case sk_Clear: return K_CLEAR;
            case sk_Del: return K_DEL;
            case sk_Mode: return K_QUIT;
            case sk_0: return '0';
            case sk_1: return '1';
            case sk_2: return '2';
            case sk_3: return '3';
            case sk_4: return '4';
            case sk_5: return '5';
            case sk_6: return '6';
            case sk_7: return '7';
            case sk_8: return '8';
            case sk_9: return '9';
            case sk_DecPnt: return '.';
            case sk_Chs: return K_NEG;
            case sk_Add: return '+';
            case sk_Sub: return '-';
            case sk_Mul: return '*';
            case sk_Div: return '/';
            case sk_Power: return '^';
            case sk_LParen: return '(';
            case sk_RParen: return ')';
            case sk_Comma: return ',';
            case sk_GraphVar: return 'x';
            case sk_Square: return K_SQUARE;
            case sk_Math: return K_SQRT;
            case sk_Sin: return K_SIN;
            case sk_Cos: return K_COS;
            case sk_Tan: return K_TAN;
            case sk_Ln: return K_LN;
            case sk_Log: return K_LOG;
            case sk_Recip: return K_RECIP;
            case sk_Graph: return K_VIEW;
            default: break;
        }
    }
}

int main(void)
{
    app_run();
    return 0;
}
