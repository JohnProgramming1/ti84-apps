#include "astro.h"
#include <string.h>

#define W 320
#define RGB(r, g, b) (uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))

#define C_BG     RGB(10, 14, 32)
#define C_HDR    RGB(38, 48, 120)
#define C_FTR    RGB(24, 30, 62)
#define C_TEXT   RGB(232, 236, 246)
#define C_DIM    RGB(140, 150, 178)
#define C_GOLD   RGB(255, 204, 64)
#define C_GREEN  RGB(120, 232, 140)
#define C_CYAN   RGB(120, 214, 255)
#define C_SEL    RGB(52, 96, 208)
#define C_BOX    RGB(26, 34, 70)
#define C_WHITE  RGB(255, 255, 255)

#define ROW_Y(i) (26 + 16 * (i))
#define ROWS 12
#define COLS 39

static const uint16_t tag_colors[8] = {
    RGB(255, 204, 64), RGB(120, 214, 255), RGB(120, 232, 140), RGB(255, 140, 120),
    RGB(200, 150, 255), RGB(255, 170, 70), RGB(150, 200, 255), RGB(255, 120, 190),
};

/* ---------------- drawing ---------------- */
static void fill(int x, int y, int w, int h, uint16_t c)
{
    uint16_t *p = FB + y * W + x;
    int i;
    for (; h > 0; h--) {
        for (i = 0; i < w; i++) p[i] = c;
        p += W;
    }
}

static void chr(int x, int y, char ch, uint16_t fg, uint16_t bg)
{
    const unsigned char *g;
    uint16_t *p;
    int r, i;
    if (x < 0 || x > W - 8) return;
    if (ch < 32 || ch > 126) ch = '?';
    g = font8x16[ch - 32];
    p = FB + y * W + x;
    for (r = 0; r < 16; r++) {
        unsigned char b = g[r];
        for (i = 0; i < 8; i++) { p[i] = (b & 0x80) ? fg : bg; b = (unsigned char)(b << 1); }
        p += W;
    }
}

static void text(int x, int y, const char *s, uint16_t fg, uint16_t bg)
{
    for (; *s; s++, x += 8) chr(x, y, *s, fg, bg);
}

/* textbook-style math: exponents, stacked fractions, no subscripts (catalog names like M31) */
#define MT_NO_SUBSCRIPTS
#include "mtext.h"

/* double-size character, foreground pixels only */
static void big(int x, int y, const char *s, uint16_t fg)
{
    for (; *s; s++, x += 16) {
        const unsigned char *g = font8x16[*s - 32];
        int r, i;
        for (r = 0; r < 16; r++)
            for (i = 0; i < 8; i++)
                if (g[r] & (0x80 >> i)) fill(x + 2 * i, y + 2 * r, 2, 2, fg);
    }
}

static int slen(const char *s) { return (int)strlen(s); }

static void frame(const char *title, const char *right, const char *footer)
{
    fill(0, 0, W, 22, C_HDR);
    text(6, 3, title, C_WHITE, C_HDR);
    if (right) text(W - 6 - 8 * slen(right), 3, right, C_GOLD, C_HDR);
    fill(0, 22, W, 2, C_GOLD);
    fill(0, 24, W, 198, C_BG);
    fill(0, 222, W, 18, C_FTR);
    text(4, 223, footer, C_DIM, C_FTR);
}


/* "3/12" style counter into buf */
static void counter(char *buf, int a, int b)
{
    char *p = buf;
    if (a >= 100) *p++ = (char)('0' + a / 100);
    if (a >= 10) *p++ = (char)('0' + a / 10 % 10);
    *p++ = (char)('0' + a % 10);
    *p++ = '/';
    if (b >= 100) *p++ = (char)('0' + b / 100);
    if (b >= 10) *p++ = (char)('0' + b / 10 % 10);
    *p++ = (char)('0' + b % 10);
    *p = 0;
}

/* ---------------- list menu ---------------- */
typedef const char *(*ItemFn)(int idx, const void *ctx);

static void list_row(int row0, int vis, int idx, int selected, ItemFn item, const void *ctx)
{
    int y = ROW_Y(row0 + vis);
    uint16_t bg = selected ? C_SEL : C_BG;
    char num[3];
    fill(0, y, W, 16, bg);
    fill(4, y + 2, 4, 12, tag_colors[idx & 7]);
    num[0] = (idx + 1 >= 10) ? (char)('0' + (idx + 1) / 10) : ' ';
    num[1] = (char)('0' + (idx + 1) % 10);
    num[2] = 0;
    text(12, y, num, selected ? C_WHITE : C_DIM, bg);
    text(36, y, item(idx, ctx), selected ? C_WHITE : C_TEXT, bg);
}

/* returns chosen index, or -1 for back. *sel is remembered by the caller. */
static int list(const char *title, const char *footer, ItemFn item, const void *ctx,
                int n, int *sel, int banner)
{
    int row0 = banner ? 3 : 0;
    int vis = ROWS - row0;
    int top = 0, redraw = 1, old, k, i;
    char cnt[8];

    if (*sel >= n) *sel = 0;
    for (;;) {
        if (*sel < top) { top = *sel; redraw = 1; }
        if (*sel >= top + vis) { top = *sel - vis + 1; redraw = 1; }
        if (redraw) {
            counter(cnt, *sel + 1, n);
            frame(title, banner ? 0 : cnt, footer);
            if (banner) {
                big(8, 28, "ASTRO", C_GOLD);
                text(96, 30, "Astronomy C 2027", C_TEXT, C_BG);
                text(96, 46, "Science Olympiad toolkit", C_DIM, C_BG);
                fill(8, 66, W - 16, 1, C_HDR);
            }
            for (i = 0; i < vis && top + i < n; i++)
                list_row(row0, i, top + i, top + i == *sel, item, ctx);
            redraw = 0;
        }
        old = *sel;
        k = plat_key();
        if (k == K_UP) *sel = (*sel + n - 1) % n;
        else if (k == K_DOWN) *sel = (*sel + 1) % n;
        else if (k == K_ENTER || k == K_RIGHT) return *sel;
        else if (k == K_CLEAR || k == K_LEFT) return -1;
        else if (k == K_QUIT) return -2;
        else if (k >= '1' && k <= '9' && k - '1' < n) { *sel = k - '1'; return *sel; }
        if (*sel != old) {
            if (*sel < top || *sel >= top + vis) continue;   /* scroll: full redraw above */
            list_row(row0, old - top, old, 0, item, ctx);
            list_row(row0, *sel - top, *sel, 1, item, ctx);
            if (!banner) {
                counter(cnt, *sel + 1, n);
                fill(W - 70, 0, 70, 22, C_HDR);
                text(W - 6 - 8 * slen(cnt), 3, cnt, C_GOLD, C_HDR);
            }
        }
    }
}

/* ---------------- document viewer ---------------- */
static const char *nth_line(const char *t, int n)
{
    while (n-- > 0) t += strlen(t) + 1;
    return t;
}

static int doc_view(const Doc *d)
{
    int pages = (d->nlines + ROWS - 1) / ROWS, page = 0, i, k;
    char cnt[8];
    for (;;) {
        const char *ln = nth_line(d->text, page * ROWS);
        counter(cnt, page + 1, pages);
        frame(d->title, cnt, "arrows: page    clear: back");
        for (i = 0; i < ROWS && page * ROWS + i < d->nlines; i++) {
            uint16_t c = C_TEXT;
            if (ln[0] == '#') c = C_GOLD;
            else if (ln[0] == '|') c = C_CYAN;
            else if (ln[0] == '>') c = C_GREEN;
            if (ln[0] == '#') fill(4, ROW_Y(i) + 15, 8 * slen(ln + 1), 1, C_HDR);
            mtext(4, ROW_Y(i), ln + 1, c, C_BG);
            ln += strlen(ln) + 1;
        }
        k = plat_key();
        if (k == K_DOWN || k == K_RIGHT || k == K_ENTER) { if (page < pages - 1) page++; }
        else if (k == K_UP || k == K_LEFT) { if (page > 0) page--; else if (k == K_LEFT) return 0; }
        else if (k == K_CLEAR) return 0;
        else if (k == K_QUIT) return -2;
    }
}

/* ---------------- calculator form ---------------- */
#define BUFLEN 14
#define VAL_X 196

static char bufs[MAXF][BUFLEN + 1];

static void calc_field(const Calc *c, int i, int selected)
{
    int y = ROW_Y(2 + i);
    uint16_t bg = selected ? C_SEL : C_BOX;
    fill(0, y, VAL_X - 4, 16, C_BG);
    text(4, y, c->in[i], selected ? C_WHITE : C_TEXT, C_BG);
    fill(VAL_X - 4, y, W - VAL_X + 4, 16, bg);
    text(VAL_X, y, bufs[i], C_WHITE, bg);
    if (selected) chr(VAL_X + 8 * slen(bufs[i]), y, '_', C_GOLD, bg);
}

static void calc_results(const Calc *c)
{
    real in[MAXF], out[MAXF];
    char s[16];
    int i, ok = 1;
    for (i = 0; i < c->nin; i++)
        if (!num_parse(bufs[i], &in[i])) ok = 0;
    if (ok) {
        for (i = 0; i < MAXF; i++) out[i] = 0;
        c->fn(in, out);
    }
    for (i = 0; i < c->nout; i++) {
        int y = ROW_Y(3 + c->nin + i);
        fill(0, y, W, 16, C_BG);
        mtext(4, y, c->out[i], C_DIM, C_BG);
        if (ok) {
            num_format(out[i], s);
            text(VAL_X, y, s, C_GREEN, C_BG);
        } else {
            text(VAL_X, y, "...", C_DIM, C_BG);
        }
    }
}

static int calc_run(const Calc *c)
{
    int sel = 0, i, k, n;
    for (i = 0; i < c->nin; i++) {
        bufs[i][0] = 0;
        if (c->def[i]) strcpy(bufs[i], c->def[i]);
    }
    frame(c->name, 0, "enter:next del [,]:EE clear:back");
    mtext(4, ROW_Y(0), c->formula, C_GOLD, C_BG);
    if (c->hint) text(4, ROW_Y(11), c->hint, C_DIM, C_BG);
    for (i = 0; i < c->nin; i++) calc_field(c, i, i == sel);
    calc_results(c);
    for (;;) {
        char *b = bufs[sel];
        int old = sel;
        k = plat_key();
        n = slen(b);
        if (k == K_QUIT) return -2;
        if (k == K_UP) sel = (sel + c->nin - 1) % c->nin;
        else if (k == K_DOWN || k == K_ENTER) sel = (sel + 1) % c->nin;
        else if (k == K_LEFT) return 0;
        else if (k == K_CLEAR) {
            if (n == 0) return 0;
            b[0] = 0;
        } else if (k == K_DEL) {
            if (n > 0) b[n - 1] = 0;
        } else if (k == '-') {
            if (n == 0 || b[n - 1] == 'E') {
                if (n < BUFLEN - 1) { b[n] = '-'; b[n + 1] = 0; }
            } else if (b[0] == '-') {
                memmove(b, b + 1, (size_t)n);
            } else if (n < BUFLEN - 1) {
                memmove(b + 1, b, (size_t)n + 1);
                b[0] = '-';
            }
        } else if ((k >= '0' && k <= '9') || k == '.' || k == 'E') {
            if (k == 'E' && (n == 0 || strchr(b, 'E'))) continue;
            if (k == '.' && (strchr(b, '.') || strchr(b, 'E'))) continue;
            if (n < BUFLEN - 1) { b[n] = (char)k; b[n + 1] = 0; }
        } else continue;
        if (sel != old) {
            calc_field(c, old, 0);
            calc_field(c, sel, 1);
        } else {
            calc_field(c, sel, 1);
            calc_results(c);
        }
    }
}

/* ---------------- quiz ---------------- */
static int para(int row, const char *s, uint16_t color)
{
    int x = 4;
    for (; *s; s++) {
        if (*s == '\n') { row++; x = 4; continue; }
        chr(x, ROW_Y(row), *s, color, C_BG);
        x += 8;
    }
    return row + 1;
}

static int quiz(void)
{
    int i = 0, shown = 0, k, r;
    char cnt[8];
    for (;;) {
        const char *q = nth_line(quiz_data, 2 * i);
        const char *a = q + strlen(q) + 1;
        counter(cnt, i + 1, quiz_count);
        frame("Quick-Fire Quiz", cnt,
              shown ? "enter: next   left: back one" : "enter: show answer   clear: back");
        text(4, ROW_Y(0), "QUESTION", C_GOLD, C_BG);
        r = para(1, q, C_TEXT);
        if (shown) {
            text(4, ROW_Y(r + 1), "ANSWER", C_GREEN, C_BG);
            para(r + 2, a, C_GREEN);
        }
        k = plat_key();
        if (k == K_QUIT) return -2;
        if (k == K_CLEAR) return 0;
        if (k == K_ENTER || k == K_RIGHT || k == K_DOWN) {
            if (!shown) shown = 1;
            else { shown = 0; i = (i + 1) % quiz_count; }
        } else if (k == K_LEFT || k == K_UP) {
            shown = 0;
            i = (i + quiz_count - 1) % quiz_count;
        }
    }
}

/* ---------------- menus ---------------- */
static const char *const home_items[] = {
    "Stars & Light", "Magnitudes & Distance", "Orbits & Mass", "Compact Objects & Cosmology",
    "Deep-Sky Objects", "Topic Notes", "Formulas, Constants, Tips", "Quick-Fire Quiz", "Credits",
};

static const char *home_item(int i, const void *ctx) { (void)ctx; return home_items[i]; }
static const char *calc_item(int i, const void *ctx) { return ((const Category *)ctx)->calcs[i].name; }

static unsigned char doc_group;
static int doc_index(int i)
{
    int j;
    for (j = 0; j < doc_count; j++)
        if (docs[j].group == doc_group && i-- == 0) return j;
    return 0;
}
static const char *doc_item(int i, const void *ctx) { (void)ctx; return docs[doc_index(i)].title; }

static void center(int y, const char *s, uint16_t c)
{
    text((W - 8 * slen(s)) / 2, y, s, c, C_BG);
}

static int credits(void)
{
    int k;
    frame("Credits", 0, "clear: back");
    big((W - 16 * 5) / 2, 34, "ASTRO", C_GOLD);
    fill(60, 72, W - 120, 1, C_HDR);
    center(84, "Design", C_DIM);
    center(100, "Wyatt Lux", C_WHITE);
    center(126, "Made exclusively for", C_DIM);
    center(142, "Addy \"Unc\" Easter", C_CYAN);
    fill(60, 166, W - 120, 1, C_HDR);
    center(174, "Installer: app_tools, commandblockguy", C_DIM);
    center(190, "CE C/C++ Toolchain   DejaVu Sans Mono", C_DIM);
    for (;;) {
        k = plat_key();
        if (k == K_QUIT) return -2;
        if (k == K_CLEAR || k == K_LEFT || k == K_ENTER) return 0;
    }
}

static int doc_menu(unsigned char group, const char *title)
{
    int sel = 0, n = 0, j, r;
    for (j = 0; j < doc_count; j++)
        if (docs[j].group == group) n++;
    for (;;) {
        doc_group = group;
        r = list(title, "enter: open    clear: back", doc_item, 0, n, &sel, 0);
        if (r < 0) return r;
        if (doc_view(&docs[doc_index(r)]) == -2) return -2;
    }
}

static int calc_menu(const Category *cat)
{
    int sel = 0, r;
    for (;;) {
        r = list(cat->name, "enter: open    clear: back", calc_item, cat, cat->n, &sel, 0);
        if (r < 0) return r;
        if (calc_run(&cat->calcs[r]) == -2) return -2;
    }
}

void app_run(void)
{
    int sel = 0, r;
    for (;;) {
        r = list("ASTRO", "arrows + enter, or 1-9   clear: quit", home_item, 0, 9, &sel, 1);
        if (r < 0) return;
        if (r < NCAT) r = calc_menu(&categories[r]);
        else if (r == 4) r = doc_menu(0, "Deep-Sky Objects");
        else if (r == 5) r = doc_menu(1, "Topic Notes");
        else if (r == 6) r = doc_menu(2, "Formulas, Constants, Tips");
        else if (r == 7) r = quiz();
        else r = credits();
        if (r == -2) return;
    }
}
