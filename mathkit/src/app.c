#include "kit.h"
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
#define C_RED    RGB(255, 140, 120)
#define C_SEL    RGB(52, 96, 208)
#define C_BOX    RGB(26, 34, 70)
#define C_AXIS   RGB(70, 80, 120)
#define C_WHITE  RGB(255, 255, 255)

#define ROW_Y(i) (26 + 16 * (i))
#define ROWS 12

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

static void plot(int x, int y, uint16_t c)
{
    if (x >= 0 && x < W && y >= 24 && y < 222) FB[y * W + x] = c;
}

static void line(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx - dy, e2;
    for (;;) {
        plot(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

static void circle(int cx, int cy, int r, uint16_t c)
{
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        plot(cx + x, cy + y, c); plot(cx - x, cy + y, c); plot(cx + x, cy - y, c); plot(cx - x, cy - y, c);
        plot(cx + y, cy + x, c); plot(cx - y, cy + x, c); plot(cx + y, cy - x, c); plot(cx - y, cy - x, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

static const unsigned char *glyph(char ch)
{
    unsigned char u = (unsigned char)ch;
    int idx;
    if (u >= 32 && u <= 126) idx = u - 32;
    else if (u >= 128 && u < 128 + NGLYPH - 95) idx = 95 + (u - 128);
    else idx = '?' - 32;
    return font8x16[idx];
}

static void chr(int x, int y, char ch, uint16_t fg, uint16_t bg)
{
    const unsigned char *g = glyph(ch);
    uint16_t *p;
    int r, i;
    if (x < 0 || x > W - 8) return;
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

/* textbook-style math: exponents, stacked fractions, subscripts and charges */
#include "mtext.h"

static void big(int x, int y, const char *s, uint16_t fg)
{
    for (; *s; s++, x += 16) {
        const unsigned char *g = glyph(*s);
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

static void counter(char *buf, int a, int b)
{
    char *p = put_int(buf, a);
    *p++ = '/';
    put_int(p, b);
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

static int list(const char *title, const char *footer, ItemFn item, const void *ctx,
                int n, int *sel, int banner)
{
    int row0 = banner ? 3 : 0;
    int vis = ROWS - row0;
    int top = 0, redraw = 1, old, k, i;
    char cnt[12];

    if (*sel >= n) *sel = 0;
    for (;;) {
        if (*sel < top) { top = *sel; redraw = 1; }
        if (*sel >= top + vis) { top = *sel - vis + 1; redraw = 1; }
        if (redraw) {
            counter(cnt, *sel + 1, n);
            frame(title, banner ? 0 : cnt, footer);
            if (banner) {
                big(8, 28, "MATHKIT", C_GOLD);
                text(128, 30, "Algebra, sequences,", C_TEXT, C_BG);
                text(128, 46, "trig, stats and more", C_DIM, C_BG);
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
            if (*sel < top || *sel >= top + vis) continue;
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
    char cnt[12];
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
#define NBUF 60
#define NUM_X 196
#define NUM_MAX 14
#define WIDE_X 92
#define WIDE_COLS 28

#ifdef KIT_HOST
#define HV
#else
#define HV static
#endif
HV char bufs[MAXF][NBUF + 2];
static real lists[MAXF][MAXL];
HV In in;
HV Out out;

static int is_wide(const Calc *c, int i) { return c->type[i] != T_NUM; }

static void calc_field(const Calc *c, int i, int selected)
{
    int y = ROW_Y(2 + i), wide = is_wide(c, i);
    int x0 = wide ? WIDE_X : NUM_X, cols = wide ? WIDE_COLS : 15, n = slen(bufs[i]);
    const char *s = bufs[i];
    uint16_t bg = selected ? C_SEL : C_BOX;
    fill(0, y, x0 - 4, 16, C_BG);
    text(4, y, c->in[i], selected ? C_WHITE : C_TEXT, C_BG);
    fill(x0 - 4, y, W - x0 + 4, 16, bg);
    if (n > cols - 1) s += n - (cols - 1);      /* long entries show their tail */
    text(x0, y, s, C_WHITE, bg);
    if (selected) chr(x0 + 8 * slen(s), y, '_', C_GOLD, bg);
}

/* fills `in` from the text boxes; returns 1 when every box is usable */
HV int calc_inputs(const Calc *c)
{
    int i;
    real v;
    for (i = 0; i < c->nin; i++) {
        const char *b = bufs[i];
        in.blank[i] = 0; in.v[i] = 0; in.txt[i] = b; in.list[i] = lists[i]; in.ln[i] = 0;
        if (c->type[i] == T_NUM || c->type[i] == T_CALC) {
            if (!*b) {
                if (!(c->flags & F_BLANKOK)) return 0;
                in.blank[i] = 1;
            } else if (!expr_eval(b, 0, 0, &in.v[i])) return 0;
        } else if (c->type[i] == T_EXPR) {
            if (!expr_eval(b, 1.2345678L, 1, &v)) return 0;
        } else {
            char part[NBUF + 2];
            int n = 0, k = 0;
            for (;; b++) {
                if (*b == ',' || !*b) {
                    part[k] = 0;
                    if (n >= MAXL || !expr_eval(part, 0, 0, &lists[i][n])) return 0;
                    n++; k = 0;
                    if (!*b) break;
                } else part[k++] = *b;
            }
            in.ln[i] = (uint8_t)n;
        }
    }
    return 1;
}

static void calc_results(const Calc *c, int run)
{
    int row = 3 + c->nin, i, ok;
    fill(0, ROW_Y(row), W, 16 * (ROWS - row), C_BG);
    ok = calc_inputs(c);
    if (!ok) { text(4, ROW_Y(row), "...", C_DIM, C_BG); return; }
    if (!run) { text(4, ROW_Y(row), "Press enter to work it out", C_DIM, C_BG); return; }
    if (c->flags & F_ONENTER) text(4, ROW_Y(row), "Working...", C_DIM, C_BG);
    out.n = 0; out.pos = 0;
    c->fn(&in, &out);
    fill(0, ROW_Y(row), W, 16, C_BG);
    for (i = 0; i < out.n && row + i < ROWS; i++) {
        char *l = out.line[i], *tab = strchr(l, '\t');
        int y = ROW_Y(row + i), tight = 0;
        if (!tab) { tab = strchr(l, '\v'); tight = 1; }
        if (tab) {
            int col;
            *tab = 0;
            col = slen(l) + 1;
            if (col < 14 && !tight) col = 14;
            mtext(4, y, l, C_DIM, C_BG);
            mtext(4 + 8 * col, y, tab + 1, C_GREEN, C_BG);
        } else mtext(4, y, l, C_TEXT, C_BG);
    }
}

static void add_ch(char *b, int max, char ch)
{
    int n = slen(b);
    if (n < max) { b[n] = ch; b[n + 1] = 0; }
}

static int calc_run(const Calc *c)
{
    int sel = 0, i, k, n, live = !(c->flags & F_ONENTER);
    for (i = 0; i < c->nin; i++) {
        bufs[i][0] = 0;
        if (c->def[i]) strcpy(bufs[i], c->def[i]);
    }
    frame(c->name, 0, live ? "enter:next  del  clear:back" : "enter:solve  del  clear:back");
    mtext(4, ROW_Y(0), c->formula, C_GOLD, C_BG);
    if (c->hint) text(4, ROW_Y(1), c->hint, C_DIM, C_BG);
    for (i = 0; i < c->nin; i++) calc_field(c, i, i == sel);
    calc_results(c, live);
    for (;;) {
        char *b = bufs[sel];
        int old = sel, t = c->type[sel], max = t == T_NUM ? NUM_MAX : NBUF, edited = 1;
        k = plat_key();
        n = slen(b);
        if (k == K_QUIT) return -2;
        if (k == K_LEFT) return 0;
        if (k == K_UP) { sel = (sel + c->nin - 1) % c->nin; edited = 0; }
        else if (k == K_DOWN || k == K_ENTER) { sel = (sel + 1) % c->nin; edited = 0; }
        else if (k == K_CLEAR) { if (n == 0) return 0; b[0] = 0; }
        else if (k == K_DEL) {
            if (n > 0) b[--n] = 0;
            if (n > 0 && b[n - 1] == C_SQRT) b[n - 1] = 0;
        }
        else if (k == K_NEG) add_ch(b, max, '-');
        else if (k == K_SQUARE) { if (n + 2 <= max) { add_ch(b, max, '^'); add_ch(b, max, '2'); } }
        else if (k == K_SQRT) { if (n + 2 <= max) { add_ch(b, max, C_SQRT); add_ch(b, max, '('); } }
        else if (k == 'x') { if (t == T_EXPR) add_ch(b, max, 'x'); else continue; }
        else if (k == ',') { if (t == T_LIST) add_ch(b, max, ','); else continue; }
        else if ((k >= '0' && k <= '9') || k == '.' || k == '+' || k == '-' || k == '*' || k == '/' ||
                 k == '^' || k == '(' || k == ')') add_ch(b, max, (char)k);
        else continue;
        if (sel != old || c->nin == 1) {
            calc_field(c, old, 0);
            calc_field(c, sel, 1);
        } else calc_field(c, sel, 1);
        if (edited) calc_results(c, live);
        else if (k == K_ENTER && !live) calc_results(c, 1);
    }
}

/* ---------------- unit circle ---------------- */
static int unit_circle(void)
{
    static const unsigned char mag[5] = {78, 68, 55, 39, 0};
    static const char *const nm[6] = {"sin", "cos", "tan", "csc", "sec", "cot"};
    int idx = 1, k, i;
    const int cx = 88, cy = 122, R = 78;
    char t[24], h[12];
    for (;;) {
        int px[16], py[16];
        char *e = put_int(h, uc_deg[idx]);
        e[0] = (char)0205; e[1] = 0;                         /* degree sign */
        frame("Unit circle", h, "arrows: move the angle   clear: back");
        line(cx - R - 8, cy, cx + R + 8, cy, C_AXIS);
        line(cx, cy - R - 8, cx, cy + R + 8, C_AXIS);
        circle(cx, cy, R, C_CYAN);
        for (i = 0; i < 16; i++) {
            int d = uc_deg[i], ref = d % 180, r, x, y;
            if (ref > 90) ref = 180 - ref;
            r = ref == 0 ? 0 : ref == 30 ? 1 : ref == 45 ? 2 : ref == 60 ? 3 : 4;
            x = mag[r]; y = mag[4 - r];
            if (d > 90 && d < 270) x = -x;
            if (d > 180) y = -y;
            px[i] = cx + x; py[i] = cy - y;
            fill(px[i] - 1, py[i] - 1, 3, 3, C_DIM);
        }
        line(cx, cy, px[idx], cy, C_RED);                  /* cosine leg */
        line(cx, cy + 1, px[idx], cy + 1, C_RED);
        line(px[idx], cy, px[idx], py[idx], C_GREEN);      /* sine leg */
        line(px[idx] + 1, cy, px[idx] + 1, py[idx], C_GREEN);
        line(cx, cy, px[idx], py[idx], C_GOLD);
        fill(px[idx] - 3, py[idx] - 3, 7, 7, C_GOLD);
        text(cx + R + 2, cy + 2, "x", C_DIM, C_BG);
        text(cx + 4, cy - R - 10, "y", C_DIM, C_BG);

        text(184, ROW_Y(0), G_THETA " = ", C_TEXT, C_BG);
        text(184 + 32, ROW_Y(0), h, C_GOLD, C_BG);
        text(184, ROW_Y(1), "  = ", C_TEXT, C_BG);
        text(184 + 32, ROW_Y(1), uc_rad[idx], C_GOLD, C_BG);
        for (i = 0; i < 6; i++) {
            int y = ROW_Y(3 + i + (i >= 3));
            uc_exact(idx, i, t);
            text(184, y, nm[i], i == 0 ? C_GREEN : i == 1 ? C_RED : C_DIM, C_BG);
            text(184 + 32, y, t, C_TEXT, C_BG);
        }
        text(184, ROW_Y(10), "Point (cos, sin)", C_DIM, C_BG);
        uc_exact(idx, 1, t);
        i = slen(t);
        t[i++] = ','; t[i++] = ' ';
        uc_exact(idx, 0, t + i);
        text(184, ROW_Y(11), "(", C_TEXT, C_BG);
        text(192, ROW_Y(11), t, C_TEXT, C_BG);
        text(192 + 8 * slen(t), ROW_Y(11), ")", C_TEXT, C_BG);

        k = plat_key();
        if (k == K_QUIT) return -2;
        if (k == K_CLEAR) return 0;
        if (k == K_RIGHT || k == K_ENTER) idx = (idx + 1) % 16;
        else if (k == K_LEFT) idx = (idx + 15) % 16;
        else if (k == K_UP || k == K_DOWN) {
            int d = (uc_deg[idx] + (k == K_UP ? 90 : 270)) % 360;
            idx = uc_index(d);
        }
    }
}

/* ---------------- menus ---------------- */
static const char *const home_items[] = {
    "Calculator", "Algebra", "Lines & Points", "Sequences & Series", "Rational Expressions",
    "Triangles & Trig", "Statistics", "Numbers & Money", "Formula Sheets", "Credits",
};

static const char *home_item(int i, const void *ctx) { (void)ctx; return home_items[i]; }
static const char *calc_item(int i, const void *ctx) { return ((const Category *)ctx)->calcs[i].name; }
static const char *doc_item(int i, const void *ctx) { (void)ctx; return docs[i].title; }

static void center(int y, const char *s, uint16_t c)
{
    text((W - 8 * slen(s)) / 2, y, s, c, C_BG);
}

static int credits(void)
{
    int k;
    frame("Credits", 0, "clear: back");
    big((W - 16 * 7) / 2, 34, "MATHKIT", C_GOLD);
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

static int doc_menu(void)
{
    int sel = 0, r;
    for (;;) {
        r = list("Formula Sheets", "enter: open    clear: back", doc_item, 0, doc_count, &sel, 0);
        if (r < 0) return r;
        if (doc_view(&docs[r]) == -2) return -2;
    }
}

static int calc_menu(const Category *cat)
{
    int sel = 0, r;
    for (;;) {
        const Calc *c;
        r = list(cat->name, "enter: open    clear: back", calc_item, cat, cat->n, &sel, 0);
        if (r < 0) return r;
        c = &cat->calcs[r];
        if (((c->flags & F_UNITCIRCLE) ? unit_circle() : calc_run(c)) == -2) return -2;
    }
}

void app_run(void)
{
    int sel = 0, r;
    for (;;) {
        r = list("MATHKIT", "arrows + enter, or 1-9   clear: quit", home_item, 0, 10, &sel, 1);
        if (r < 0) return;
        if (r == 0) r = calc_run(&calculator_calc);
        else if (r <= NCAT) r = calc_menu(&categories[r - 1]);
        else if (r == NCAT + 1) r = doc_menu();
        else r = credits();
        if (r == -2) return;
    }
}
