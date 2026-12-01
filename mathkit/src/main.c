/* TI-84 Plus CE entry point and key reading. Everything else is in app.c. */
#include "kit.h"
#include <ti/getcsc.h>

int plat_key(void)
{
    for (;;) {
        switch (os_GetCSC()) {
            case sk_Up: return K_UP;
            case sk_Down: return K_DOWN;
            case sk_Left: return K_LEFT;
            case sk_Right: return K_RIGHT;
            case sk_Enter: return K_ENTER;
            case sk_2nd: return K_ENTER;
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
            default: break;
        }
    }
}

int main(void)
{
    app_run();
    return 0;
}
