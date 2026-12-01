/* TI-84 Plus CE entry point and key reading. Everything else is in app.c. */
#include "kit.h"
#include <ti/getcsc.h>
#include <ti/vars.h>

/* Theme and sig-fig setting are kept in a tiny AppVar so they survive leaving the app. */
#define CFG_NAME "AVOCADOC"
#define CFG_SIZE (1 + NSET)

int plat_load(unsigned char *set)
{
    var_t *v = os_GetAppVarData(CFG_NAME, 0);
    int i;
    if (!v || v->size != CFG_SIZE || v->data[0] != 1) return 0;
    for (i = 0; i < NSET; i++) set[i] = v->data[1 + i];
    return 1;
}

void plat_save(const unsigned char *set)
{
    int archived = 0, i;
    var_t *v = os_GetAppVarData(CFG_NAME, &archived);
    if (v && (archived || v->size != CFG_SIZE)) return;   /* cannot write there: leave it alone */
    if (!v) v = os_CreateAppVar(CFG_NAME, CFG_SIZE);
    if (!v) return;
    v->data[0] = 1;
    for (i = 0; i < NSET; i++) v->data[1 + i] = set[i];
}

/* [alpha] once: the next key is a capital letter. [alpha] twice: lowercase.
   [2nd]: the yellow functions (EE, 10^, e^, sqrt, quit). */
int kit_shift;   /* 0 none, 1 = 2nd, 2 = ALPHA (capital), 3 = alpha (lowercase) */

static char letter(uint8_t k)
{
    switch (k) {
        case sk_Math: return 'A';   case sk_Apps: return 'B';   case sk_Prgm: return 'C';
        case sk_Recip: return 'D';  case sk_Sin: return 'E';    case sk_Cos: return 'F';
        case sk_Tan: return 'G';    case sk_Power: return 'H';  case sk_Square: return 'I';
        case sk_Comma: return 'J';  case sk_LParen: return 'K'; case sk_RParen: return 'L';
        case sk_Div: return 'M';    case sk_Log: return 'N';    case sk_7: return 'O';
        case sk_8: return 'P';      case sk_9: return 'Q';      case sk_Mul: return 'R';
        case sk_Ln: return 'S';     case sk_4: return 'T';      case sk_5: return 'U';
        case sk_6: return 'V';      case sk_Sub: return 'W';    case sk_Store: return 'X';
        case sk_1: return 'Y';      case sk_2: return 'Z';
        default: return 0;
    }
}

int plat_key(void)
{
    for (;;) {
        uint8_t k = os_GetCSC();
        int sh = kit_shift;
        if (!k) continue;
        if (k == sk_Alpha) { kit_shift = sh == 2 ? 3 : sh == 3 ? 0 : 2; return K_SHIFT; }
        if (k == sk_2nd) { kit_shift = sh == 1 ? 0 : 1; return K_SHIFT; }
        kit_shift = 0;
        if (sh >= 2) {
            char c = letter(k);
            if (c) return sh == 3 ? c + ('a' - 'A') : c;
            if (k == sk_0) return ' ';
            /* any other key: fall through and act normally */
        }
        if (sh == 1) {
            switch (k) {
                case sk_Mode: return K_QUIT;
                case sk_Comma: return 'E';          /* EE: 6.022E23 */
                case sk_Log: return K_TENX;
                case sk_Ln: return K_EXP;
                case sk_Square: return K_SQRT;
                case sk_Div: return K_ECONST;
                default: break;                     /* other keys work as if [2nd] was not pressed */
            }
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
            case sk_Store: return '>';              /* the reaction arrow */
            case sk_Log: return K_LOG;
            case sk_Ln: return K_LN;
            case sk_GraphVar: return 'x';
            case sk_Square: return K_SQUARE;
            case sk_Math: return K_SQRT;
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
