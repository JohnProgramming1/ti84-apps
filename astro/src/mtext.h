/* mtext.h: draws one line of text the way a textbook prints it.
     x^2, r^(n-k)          exponents raised and smaller
     H2O, g8, v0, log10    numbers after a letter become subscripts
     Fe3+, OH-, NH4+, e-   charges raised
     1s2 2p6, sp3d2        electron configurations and hybrid orbitals raised
     3/8, 32/7             whole-number fractions stacked
   It never draws wider than the plain text, so layouts that fit still fit.
   Include it in app.c after fill() and chr(); it needs W, FB and small5x7[]. */
extern const unsigned char small5x7[95][7];

static void mt_glyph(int x, int y, char c, uint16_t fg)
{
    unsigned char u = (unsigned char)c;
    const unsigned char *g;
    int r, i;
    if (u < 32 || u > 126) u = '?';
    if (x < 0 || x > W - 5) return;
    g = small5x7[u - 32];
    for (r = 0; r < 7; r++)
        for (i = 0; i < 5; i++)
            if (g[r] & (0x80 >> i)) FB[(y + r) * W + x + i] = fg;
}

/* a run of small characters, raised (up = 1) or lowered (up = 0); returns its width */
#ifdef MT_TRACE
void mt_trace(int kind, const char *s, int n);
#define MTT(k, s, n) mt_trace(k, s, n)
#else
#define MTT(k, s, n) ((void)0)
#endif
static int mt_small(int x, int y, const char *s, int n, int up, uint16_t fg, uint16_t bg)
{
    int i, w = 6 * n + 1;
    MTT(up ? '^' : '_', s, n);
    if (x + w > W) return 0;
    fill(x, y, w, 16, bg);
    for (i = 0; i < n; i++) mt_glyph(x + 1 + 6 * i, y + (up ? 1 : 8), s[i], fg);
    return w;
}

static int mt_dig(char c) { return c >= '0' && c <= '9'; }
static int mt_up(char c) { return c >= 'A' && c <= 'Z'; }
static int mt_low(char c) { return c >= 'a' && c <= 'z'; }
static int mt_alpha(char c) { return mt_up(c) || mt_low(c); }
static int mt_word(char c) { return mt_alpha(c) || mt_dig(c) || c == '(' || c == ')' || c == '[' || c == ']'; }
static int mt_plain(const char *s, int n)        /* every character exists in the small font */
{
    int i;
    for (i = 0; i < n; i++) if ((unsigned char)s[i] < 32 || (unsigned char)s[i] > 126) return 0;
    return 1;
}

/* 6.022E23, 4E12, 0.5: a number, not a formula */
static int mt_number(const char *s, int a, int b)
{
    int i = a;
    while (i < b && (mt_dig(s[i]) || s[i] == '.')) i++;
    if (i < b && s[i] == 'E') { i++; while (i < b && mt_dig(s[i])) i++; }
    return i == b && i > a;
}

static int mtext(int x, int y, const char *s, uint16_t fg, uint16_t bg)
{
    int i = 0, n, ws = 0, we = 0;
    if (s[0] == '\001') {                 /* "type exactly this": draw it plain */
        for (s++; *s && x <= W - 8; s++, x += 8) chr(x, y, *s, fg, bg);
        return x;
    }
    n = (int)strlen(s);
    while (i < n && x <= W - 8) {
        char c = s[i];
        int lw = ws;                       /* start of the word that ends just before this character */
        (void)lw;
        if (!mt_word(c) || (i == ws && (c == '(' || c == '['))) { ws = i + 1; }
        else if (i == ws) { we = i; while (we < n && mt_word(s[we])) we++; }

        /* exponent: ^2  ^-1  ^x  ^(n - k) */
        if (c == '^' && i + 1 < n) {
            int a = i + 1, b = a, next;
            if (s[a] == '(') {
                int lvl = 1;
                b = a + 1;
                while (b < n && lvl) { if (s[b] == '(') lvl++; else if (s[b] == ')') lvl--; if (lvl) b++; }
                if (b < n && b - a - 1 > 0 && b - a - 1 <= 16 && mt_plain(s + a + 1, b - a - 1)) {
                    x += mt_small(x, y, s + a + 1, b - a - 1, 1, fg, bg);
                    i = b + 1; ws = i;
                    continue;
                }
            } else {
                if (s[b] == '-' || s[b] == '+') b++;
                if (b < n && mt_dig(s[b])) { while (b < n && (mt_dig(s[b]) || (s[b] == '.' && b + 1 < n && mt_dig(s[b + 1])))) b++; }
                else if (b < n && mt_alpha(s[b]) && (b + 1 >= n || !mt_alpha(s[b + 1]))) b++;   /* ^x but not ^coef */
                else b = a;
                next = b;
                if (b > a && mt_plain(s + a, b - a)) {
                    x += mt_small(x, y, s + a, b - a, 1, fg, bg);
                    i = next; ws = i; we = i;
                    continue;
                }
            }
        }

        /* digits right after a letter or a bracket (apps with catalog names like M31 turn this off) */
#ifndef MT_NO_SUBSCRIPTS
        if (mt_dig(c) && i > ws && (mt_alpha(s[i - 1]) || s[i - 1] == ')' || s[i - 1] == ']') && !mt_number(s, ws, we)) {
            int b = i, up = 0, sign = 0, k;
            while (b < n && mt_dig(s[b])) b++;
            if (s[ws] != 's' && b + 1 < n && (s[b] == 's' || s[b] == 'p' || s[b] == 'd' || s[b] == 'f') && mt_dig(s[b + 1])) {
                MTT('.', s + i, 1);
                chr(x, y, c, fg, bg); x += 8; i++;          /* the 4 in [Ar]4s2 is a shell number */
                continue;
            }
            if (i >= 2 && mt_dig(s[i - 2]) && (s[i - 1] == 's' || s[i - 1] == 'p' || s[i - 1] == 'd' || s[i - 1] == 'f') &&
                (i < 3 || !mt_alpha(s[i - 3])))
                up = 1;                                         /* 4s2 3d5 */
            else {
                int hyb = s[ws] == 's';
                for (k = ws; k < we && hyb; k++) if (!(mt_dig(s[k]) || s[k] == 's' || s[k] == 'p' || s[k] == 'd')) hyb = 0;
                if (hyb) up = 1;                                /* sp3d2 */
                else if ((s[b] == '+' || s[b] == '-') && (b + 1 >= n || !mt_word(s[b + 1]) || s[b + 1] == ')' || s[b + 1] == ']') &&
                         mt_up(s[ws]) && (i - ws == 1 || (i - ws == 2 && mt_low(s[ws + 1])))) {
                    up = 1; sign = 1;                           /* Fe3+ Cu2+ O2- */
                }
            }
            if (!up && b + 1 < n && s[b] == '/' && mt_dig(s[b + 1])) {   /* t1/2 */
                int e = b + 1;
                while (e < n && mt_dig(s[e])) e++;
                if (e >= n || !mt_word(s[e])) b = e;
            }
            x += mt_small(x, y, s + i, b - i + sign, up, fg, bg);
            i = b + sign;
            continue;
        }

#endif
        /* a charge sign: H3O+  OH-  A-  e- */
#ifndef MT_NO_SUBSCRIPTS
        if ((c == '+' || c == '-') && i > 0 && lw < i && mt_word(s[i - 1]) &&
            (i + 1 >= n || s[i + 1] == ' ' || s[i + 1] == ',' || s[i + 1] == ')' || s[i + 1] == ']' || s[i + 1] == '/' ||
             (s[i + 1] == '.' && (i + 2 >= n || s[i + 2] == ' ')))) {
            int k, cap = 0;
            for (k = lw; k < i; k++) if (mt_up(s[k])) cap = 1;
            for (k = lw + 1; k < i; k++) if (mt_low(s[k]) && mt_low(s[k - 1])) cap = 0;   /* "Cubic+" is a word, not an ion */
            if (i - lw == 1 && s[lw] == 'e') cap = 1;
#ifdef G_DELTA
            if (lw > 0 && s[lw - 1] == G_DELTA[0]) cap = 0;    /* "dH-" means a negative change, not a charge */
#endif
            if (cap && !mt_number(s, lw, i)) {
                x += mt_small(x, y, s + i, 1, 1, fg, bg);
                i++;
                continue;
            }
        }

#endif
        /* a whole-number fraction: 3/8 */
        if (mt_dig(c) && (i == 0 || s[i - 1] == '(' || s[i - 1] == '[' ||
                          !(mt_word(s[i - 1]) || s[i - 1] == '.' || s[i - 1] == '/' || s[i - 1] == '^' ||
                            (unsigned char)s[i - 1] >= 128))) {      /* not after a root sign: sqrt3/2 means (sqrt3)/2 */
            int a = i, b = i, d, e;
            while (b < n && mt_dig(s[b])) b++;
            int range = i >= 2 && s[i - 1] == '-' && mt_dig(s[i - 2]);     /* 8-20/25 is a range */
            if (!range && b < n && s[b] == '/' && b + 1 < n && mt_dig(s[b + 1]) && b - a <= 3) {
                d = b + 1; e = d;
                while (e < n && mt_dig(s[e])) e++;
                if (e - d <= 3 && !(e + 1 < n && s[e] == ',' && mt_dig(s[e + 1])) && (e >= n || !(mt_word(s[e]) || s[e] == '.' || s[e] == '/' || s[e] == '^') || s[e] == ')' || s[e] == ']')) {
                    int nn = b - a, nd = e - d, m = nn > nd ? nn : nd, w = 6 * m + 3, k;
                    if (x + w > W) break;
                    MTT('/', s + a, e - a);
                    fill(x, y, w, 16, bg);
                    for (k = 0; k < nn; k++) mt_glyph(x + 2 + 6 * k + 3 * (m - nn), y, s[a + k], fg);
                    fill(x + 1, y + 7, w - 2, 1, fg);
                    for (k = 0; k < nd; k++) mt_glyph(x + 2 + 6 * k + 3 * (m - nd), y + 9, s[d + k], fg);
                    x += w;
                    i = e;
                    continue;
                }
            }
        }

        MTT('.', s + i, 1);
        chr(x, y, c, fg, bg);
        x += 8;
        i++;
    }
    return x;
}
