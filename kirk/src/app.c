#include "kit.h"
#include "sym.h"
#include <string.h>
#include <math.h>

#define W 320
#define RGB(r, g, b) (uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))

/* ---------------- themes ---------------- */
typedef struct {
    const char *name;
    uint16_t bg, hdr, ftr, box, text, dim, good, info, bad, axis;
    uint8_t light;
} Bg;
static const Bg bgs[] = {
    {"Midnight", RGB(10, 14, 32), RGB(38, 48, 120), RGB(24, 30, 62), RGB(26, 34, 70), RGB(232, 236, 246), RGB(140, 150, 178),
     RGB(120, 232, 140), RGB(120, 214, 255), RGB(255, 140, 120), RGB(70, 80, 120), 0},
    {"Black", RGB(0, 0, 0), RGB(44, 44, 48), RGB(22, 22, 24), RGB(36, 36, 40), RGB(240, 240, 240), RGB(150, 150, 156),
     RGB(110, 230, 130), RGB(110, 200, 255), RGB(255, 130, 110), RGB(80, 80, 84), 0},
    {"Paper", RGB(246, 244, 236), RGB(52, 62, 104), RGB(222, 218, 206), RGB(228, 225, 214), RGB(24, 26, 34), RGB(104, 108, 122),
     RGB(0, 118, 52), RGB(0, 88, 170), RGB(190, 40, 30), RGB(170, 170, 176), 1},
    {"Forest", RGB(8, 24, 16), RGB(24, 84, 52), RGB(14, 40, 26), RGB(18, 50, 32), RGB(230, 244, 232), RGB(140, 172, 150),
     RGB(150, 240, 150), RGB(140, 220, 230), RGB(255, 150, 120), RGB(60, 100, 76), 0},
    {"Grape", RGB(26, 12, 34), RGB(88, 40, 110), RGB(44, 22, 56), RGB(54, 28, 68), RGB(244, 232, 246), RGB(176, 150, 184),
     RGB(140, 236, 160), RGB(150, 210, 255), RGB(255, 140, 130), RGB(100, 70, 116), 0},
    {"Slate", RGB(28, 32, 38), RGB(58, 70, 86), RGB(40, 46, 54), RGB(48, 54, 64), RGB(236, 238, 242), RGB(150, 158, 170),
     RGB(130, 230, 150), RGB(130, 210, 250), RGB(255, 140, 120), RGB(84, 92, 104), 0},
};
#define NBG ((int)(sizeof bgs / sizeof bgs[0]))
typedef struct { const char *name; uint16_t bright, dark; } Named;
static const Named accents[] = {
    {"Gold", RGB(255, 204, 64), RGB(150, 100, 0)},     {"Cyan", RGB(110, 220, 255), RGB(0, 110, 160)},
    {"Green", RGB(130, 235, 130), RGB(20, 120, 40)},   {"Pink", RGB(255, 140, 200), RGB(190, 40, 120)},
    {"Orange", RGB(255, 160, 70), RGB(190, 90, 0)},    {"Purple", RGB(200, 160, 255), RGB(110, 60, 190)},
    {"Red", RGB(255, 120, 110), RGB(190, 40, 40)},     {"White", RGB(255, 255, 255), RGB(30, 30, 40)},
};
static const Named sels[] = {
    {"Blue", RGB(52, 96, 208), 0},    {"Teal", RGB(0, 130, 130), 0},   {"Green", RGB(30, 130, 70), 0},
    {"Purple", RGB(110, 70, 190), 0}, {"Pink", RGB(190, 60, 120), 0},  {"Orange", RGB(200, 100, 20), 0},
    {"Red", RGB(180, 50, 50), 0},     {"Gray", RGB(96, 102, 116), 0},
};
#define NACC 8
#define NSEL 8
typedef struct { const char *name; uint8_t bg, acc, sel; } Preset;
static const Preset presets[] = {
    {"Midnight Gold", 0, 0, 0}, {"Blackout", 1, 1, 7}, {"Paper", 2, 4, 0},  {"Forest", 3, 0, 2},
    {"Grape Soda", 4, 3, 3},    {"Slate", 5, 4, 1},    {"Matrix", 1, 2, 2}, {"Sunset", 0, 4, 6},
    {"Ice", 2, 1, 1},
};
#define NPRE ((int)(sizeof presets / sizeof presets[0]))

static unsigned char th[NSET];                 /* background, accent, highlight, decimals */
int kit_dig = 6;
static const char *const g_names[3] = {"6 digits", "8 digits", "10 digits"};
static uint16_t c_bg, c_hdr, c_ftr, c_box, c_text, c_dim, c_gold, c_hacc, c_green, c_cyan, c_red, c_sel, c_axis;

static void apply_theme(void)
{
    const Bg *b;
    if (th[0] >= NBG) th[0] = 0;
    if (th[1] >= NACC) th[1] = 0;
    if (th[2] >= NSEL) th[2] = 0;
    if (th[3] > 2) th[3] = 0;
    kit_dig = th[3] == 0 ? 6 : th[3] == 1 ? 8 : 10;
    b = &bgs[th[0]];
    c_bg = b->bg; c_hdr = b->hdr; c_ftr = b->ftr; c_box = b->box; c_text = b->text; c_dim = b->dim;
    c_green = b->good; c_cyan = b->info; c_red = b->bad; c_axis = b->axis;
    c_hacc = accents[th[1]].bright;
    c_gold = b->light ? accents[th[1]].dark : accents[th[1]].bright;
    c_sel = sels[th[2]].bright;
}

#define C_BG     c_bg
#define C_HDR    c_hdr
#define C_FTR    c_ftr
#define C_TEXT   c_text
#define C_DIM    c_dim
#define C_GOLD   c_gold
#define C_HACC   c_hacc
#define C_GREEN  c_green
#define C_CYAN   c_cyan
#define C_RED    c_red
#define C_SEL    c_sel
#define C_BOX    c_box
#define C_AXIS   c_axis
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
    if (right) text(W - 6 - 8 * slen(right), 3, right, C_HACC, C_HDR);
    fill(0, 22, W, 2, C_HACC);
    fill(0, 24, W, 198, C_BG);
    fill(0, 222, W, 18, C_FTR);
    text(4, 223, footer, C_DIM, C_FTR);
    (void)C_RED; (void)C_AXIS;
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
                big(8, 28, "KIRK", C_GOLD);
                text(84, 30, "Calculus", C_TEXT, C_BG);
                text(84, 46, "derivatives, integrals, more", C_DIM, C_BG);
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
                text(W - 6 - 8 * slen(cnt), 3, cnt, C_HACC, C_HDR);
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
    text(4, y, c->in[i], selected ? C_GOLD : C_TEXT, C_BG);
    fill(x0 - 4, y, W - x0 + 4, 16, bg);
    if (n > cols - 1) s += n - (cols - 1);      /* long entries show their tail */
    text(x0, y, s, selected ? C_WHITE : C_TEXT, bg);
    if (selected) chr(x0 + 8 * slen(s), y, '_', C_HACC, bg);
}

static int vars_for(int t) { return t == T_EXPRY ? (V_X | V_Y) : t == T_EXPRT ? V_T : V_X; }

/* fills `in` from the text boxes; returns 1 when every box is usable */
HV int calc_inputs(const Calc *c)
{
    int i, t;
    sym_reset();
    for (i = 0; i < c->nin; i++) {
        const char *b = bufs[i];
        t = c->type[i];
        in.blank[i] = 0; in.v[i] = 0; in.txt[i] = b; in.list[i] = lists[i]; in.ln[i] = 0;
        if (!*b && t != T_LIST) {
            if (!(c->flags & F_BLANKOK)) return 0;
            in.blank[i] = 1;
        } else if (t == T_NUM || t == T_CALC) {
            if (!expr_eval(b, 0, 0, &in.v[i])) return 0;
        } else if (t == T_EXPR || t == T_EXPRY || t == T_EXPRT) {
            if (!expr_ok(b, vars_for(t))) return 0;
        } else {
            char part[NBUF + 2];
            int n = 0, k = 0;
            if (!*b) return 0;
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

static void out_line(int row, const char *l, int truncated)
{
    const char *tab = strchr(l, '\t');
    int y = ROW_Y(row), tight = 0;
    char lab[44];
    if (truncated) { text(4, y, "more lines: press [graph] to see all", C_DIM, C_BG); return; }
    if (!tab) { tab = strchr(l, '\v'); tight = 1; }
    if (tab) {
        int col = (int)(tab - l), n = col;
        memcpy(lab, l, (size_t)n); lab[n] = 0;
        col = n + 1;
        if (col < 14 && !tight) col = 14;
        mtext(4, y, lab, C_DIM, C_BG);
        mtext(4 + 8 * col, y, tab + 1, C_GREEN, C_BG);
    } else mtext(4, y, l, C_TEXT, C_BG);
}

/* every result line, a screen at a time */
static int view_lines(const char *title)
{
    int pages = (out.n + ROWS - 1) / ROWS, page = 0, i, k;
    char cnt[12];
    for (;;) {
        counter(cnt, page + 1, pages);
        frame(title, cnt, "arrows: page    clear: back");
        for (i = 0; i < ROWS && page * ROWS + i < out.n; i++) out_line(i, out.line[page * ROWS + i], 0);
        k = plat_key();
        if (k == K_QUIT) return -2;
        if (k == K_DOWN || k == K_RIGHT || k == K_ENTER) { if (page < pages - 1) page++; else if (k == K_ENTER) return 0; }
        else if (k == K_UP || k == K_LEFT) { if (page > 0) page--; }
        else if (k == K_CLEAR) return 0;
    }
}

static int last_overflow;
static void show_results(const Calc *c)
{
    int row = 3 + c->nin, room = ROWS - row, i;
    fill(0, ROW_Y(row), W, 16 * room, C_BG);
    last_overflow = out.n > room;
    for (i = 0; i < out.n && i < room; i++) out_line(row + i, out.line[i], last_overflow && i == room - 1);
}

static void draw_form(const Calc *c, int sel)
{
    int i, live = !(c->flags & F_ONENTER);
    frame(c->name, slen(c->name) <= 33 ? "rad" : 0,
          live ? "enter:next  del  clear:back" : "enter:solve  del  clear:back");
    mtext(4, ROW_Y(0), c->formula, C_GOLD, C_BG);
    if (c->hint) text(4, ROW_Y(1), c->hint, C_DIM, C_BG);
    for (i = 0; i < c->nin; i++) calc_field(c, i, i == sel);
}

static int graph_view(const char *expr, real xmin, real xmax);

/* returns 1 when the whole screen was replaced (caller redraws), -2 to quit */
static int calc_results(const Calc *c, int run)
{
    int row = 3 + c->nin, ok, r;
    fill(0, ROW_Y(row), W, 16 * (ROWS - row), C_BG);
    last_overflow = 0;
    ok = calc_inputs(c);
    if (!ok) { text(4, ROW_Y(row), "...", C_DIM, C_BG); return 0; }
    if (!run) { text(4, ROW_Y(row), "Press enter to work it out", C_DIM, C_BG); return 0; }
    if (c->flags & F_GRAPH) {
        if (in.v[2] <= in.v[1]) { text(4, ROW_Y(row), "x max must be larger than x min", C_DIM, C_BG); return 0; }
        return graph_view(bufs[0], in.v[1], in.v[2]) == -2 ? -2 : 1;
    }
    if (c->flags & F_ONENTER) text(4, ROW_Y(row), "Working...", C_DIM, C_BG);
    out.n = 0; out.pos = 0;
    c->fn(&in, &out);
    if (out.n > ROWS - row && (c->flags & F_ONENTER)) {
        r = view_lines(c->name);
        if (r == -2) return -2;
        return 1;
    }
    show_results(c);
    return 0;
}

static void add_ch(char *b, int max, char ch)
{
    int n = slen(b);
    if (n < max) { b[n] = ch; b[n + 1] = 0; }
}
static void add_str(char *b, int max, const char *w)
{
    if (slen(b) + slen(w) <= max) while (*w) add_ch(b, max, *w++);
}
static const char *const tokens[] = {"arcsin(", "arccos(", "arctan(", "sin(", "cos(", "tan(", "log(", "10^(",
                                     "ln(", "e^(", G_SQRT "(", "^(-1)", 0};

static int calc_run(const Calc *c)
{
    int sel = 0, i, k, n, live = !(c->flags & F_ONENTER), r;
    unsigned fresh = 0;   /* fields still holding their default: the first key typed replaces it */
    for (i = 0; i < c->nin; i++) {
        bufs[i][0] = 0;
        if (c->def[i]) { strcpy(bufs[i], c->def[i]); fresh |= 1u << i; }
    }
    draw_form(c, sel);
    if (calc_results(c, live) == -2) return -2;
    for (;;) {
        char *b = bufs[sel];
        int old = sel, t = c->type[sel], max = t == T_NUM ? NUM_MAX : NBUF, edited = 1;
        const char *ins = 0;
        k = plat_key();
        n = slen(b);
        if (k == K_QUIT) return -2;
        if (k == K_LEFT) return 0;
        if (k == K_VIEW) {
            if (last_overflow) {
                if (view_lines(c->name) == -2) return -2;
                draw_form(c, sel);
                show_results(c);
            }
            continue;
        }
        if (fresh & (1u << sel)) {
            if (k == K_DEL) fresh &= ~(1u << sel);
            else if (k != K_UP && k != K_DOWN && k != K_ENTER && k != K_CLEAR && k != K_RIGHT) {
                fresh &= ~(1u << sel);
                b[0] = 0; n = 0;
            }
        }
        if (k == K_UP) { sel = (sel + c->nin - 1) % c->nin; edited = 0; }
        else if (k == K_DOWN || k == K_ENTER) { sel = (sel + 1) % c->nin; edited = 0; }
        else if (k == K_CLEAR) { if (n == 0) return 0; b[0] = 0; }
        else if (k == K_DEL) {
            int j, done = 0;
            for (j = 0; tokens[j] && !done; j++) {
                int L = slen(tokens[j]);
                if (n >= L && !strcmp(b + n - L, tokens[j])) { b[n - L] = 0; done = 1; }
            }
            if (!done && n > 0) b[n - 1] = 0;
        }
        else if (k == K_NEG) add_ch(b, max, '-');
        else if (k == K_SQUARE) ins = "^2";
        else if (k == K_SQRT) ins = G_SQRT "(";
        else if (k == K_SIN) ins = "sin(";
        else if (k == K_COS) ins = "cos(";
        else if (k == K_TAN) ins = "tan(";
        else if (k == K_ASIN) ins = "arcsin(";
        else if (k == K_ACOS) ins = "arccos(";
        else if (k == K_ATAN) ins = "arctan(";
        else if (k == K_LN) ins = "ln(";
        else if (k == K_LOG) ins = "log(";
        else if (k == K_EXP) ins = "e^(";
        else if (k == K_TENX) ins = "10^(";
        else if (k == K_PI) ins = G_PI;
        else if (k == K_E) ins = "e";
        else if (k == K_RECIP) ins = "^(-1)";
        else if (k == 'x') {
            if (t == T_EXPRT) add_ch(b, max, 't');
            else if (t == T_EXPR || t == T_EXPRY) add_ch(b, max, 'x');
            else continue;
        }
        else if (k == 'y') { if (t == T_EXPRY) add_ch(b, max, 'y'); else continue; }
        else if (k == ',') { if (t == T_LIST) add_ch(b, max, ','); else continue; }
        else if ((k >= '0' && k <= '9') || k == '.' || k == '+' || k == '-' || k == '*' || k == '/' ||
                 k == '^' || k == '(' || k == ')') add_ch(b, max, (char)k);
        else continue;
        if (ins) add_str(b, max, ins);
        if (sel != old || c->nin == 1) {
            calc_field(c, old, 0);
            calc_field(c, sel, 1);
        } else calc_field(c, sel, 1);
        r = 0;
        if (edited) r = calc_results(c, live);
        else if (k == K_ENTER && !live) r = calc_results(c, 1);
        if (r == -2) return -2;
        if (r == 1) { draw_form(c, sel); show_results(c); }
    }
}

/* ---------------- graph and trace ---------------- */
#define GX 320
#define GTOP 24
#define GH 198
static real gf[GX], gd[GX];

static void gplot(int x, int y, uint16_t c)
{
    if (x >= 0 && x < W && y >= GTOP && y < GTOP + GH) FB[y * W + x] = c;
}
static void gline(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx - dy, e2, guard = 0;
    for (;;) {
        gplot(x0, y0, c);
        if ((x0 == x1 && y0 == y1) || ++guard > 2000) break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}
static int ypix(real v, real ymin, real ymax)
{
    real p = GTOP + GH - 1 - (v - ymin) / (ymax - ymin) * (GH - 1);
    if (p < -5000) p = -5000;
    if (p > 5000) p = 5000;
    return (int)(p < 0 ? p - 0.5L : p + 0.5L);
}
static void gcurve(const real *v, real ymin, real ymax, uint16_t c)
{
    int i, py = 0, have = 0;
    for (i = 0; i < GX; i++) {
        int y;
        if (is_bad(v[i])) { have = 0; continue; }
        y = ypix(v[i], ymin, ymax);
        if (have && (py - y < GH && y - py < GH)) gline(i - 1, py, i, y, c);
        else gplot(i, y, c);
        py = y; have = 1;
    }
}
static int graph_view(const char *expr, real xmin, real xmax)
{
    int f, d, i, tx = GX / 2, k, recalc = 1, showd = 1;
    real ymin = -1, ymax = 1, dx = 1;
    char foot[48], t[24];
    sym_reset();
    f = sym_parse(expr, V_X);
    if (f < 0) return 0;
    d = sym_simp(sym_diff(f, N_X));
    for (;;) {
        if (recalc) {
            static real tmp[64];
            int m = 0, j, lo, hi;
            frame("Graph: working...", "rad", "");
            dx = (xmax - xmin) / (GX - 1);
            for (i = 0; i < GX; i++) { real x = xmin + dx * i; gf[i] = sym_eval(f, x, 0); gd[i] = sym_eval(d, x, 0); }
            for (i = 0; i < GX; i += 5) if (!is_bad(gf[i]) && m < 64) tmp[m++] = gf[i];
            for (i = 1; i < m; i++) for (j = i; j > 0 && tmp[j - 1] > tmp[j]; j--) { real s = tmp[j]; tmp[j] = tmp[j - 1]; tmp[j - 1] = s; }
            if (m == 0) { ymin = -10; ymax = 10; }
            else {
                lo = m / 20; hi = m - 1 - m / 20;
                ymin = tmp[lo]; ymax = tmp[hi];
                if (ymax - ymin < 1e-9L * (1 + fabsl(ymax))) { ymin -= 1; ymax += 1; }
                { real pad = (ymax - ymin) * 0.12L; ymin -= pad; ymax += pad; }
            }
            recalc = 0;
        }
        frame(showd ? "f(x)  and  f'(x)" : "f(x)", "rad", "");
        text(6 + 8 * 0, 3, "f(x)", C_HACC, C_HDR);
        if (showd) text(6 + 8 * 11, 3, "f'(x)", C_CYAN, C_HDR);
        if (ymin < 0 && ymax > 0) gline(0, ypix(0, ymin, ymax), GX - 1, ypix(0, ymin, ymax), C_AXIS);
        if (xmin < 0 && xmax > 0) { int ax = (int)(-xmin / dx + 0.5L); gline(ax, GTOP, ax, GTOP + GH - 1, C_AXIS); }
        if (showd) gcurve(gd, ymin, ymax, C_CYAN);
        gcurve(gf, ymin, ymax, C_GOLD);
        if (!is_bad(gf[tx])) {                      /* tangent line at the trace point */
            real x0 = xmin + dx * tx, m = gd[tx];
            int py = ypix(gf[tx], ymin, ymax);
            if (!is_bad(m)) gline(0, ypix(gf[tx] + m * (xmin - x0), ymin, ymax), GX - 1, ypix(gf[tx] + m * (xmax - x0), ymin, ymax), C_GREEN);
            for (i = -2; i <= 2; i++) { gplot(tx + i, py, C_RED); gplot(tx, py + i, C_RED); }
        } else gline(tx, GTOP, tx, GTOP + GH - 1, C_DIM);
        foot[0] = 0;
        strcpy(foot, "x="); num_fmt(clean(xmin + dx * tx), 4, t); strcat(foot, t);
        strcat(foot, " f="); if (is_bad(gf[tx])) strcat(foot, "undef"); else { num_fmt(clean(gf[tx]), 4, t); strcat(foot, t); }
        strcat(foot, " f'="); if (is_bad(gd[tx])) strcat(foot, "undef"); else { num_fmt(clean(gd[tx]), 4, t); strcat(foot, t); }
        fill(0, 222, W, 18, C_FTR);
        text(4, 223, foot, C_TEXT, C_FTR);
        k = plat_key();
        if (k == K_QUIT) return -2;
        if (k == K_CLEAR) return 0;
        if (k == K_LEFT) tx = tx >= 4 ? tx - 4 : 0;
        else if (k == K_RIGHT) tx = tx <= GX - 5 ? tx + 4 : GX - 1;
        else if (k == K_UP) tx = tx >= 32 ? tx - 32 : 0;
        else if (k == K_DOWN) tx = tx <= GX - 33 ? tx + 32 : GX - 1;
        else if (k == K_ENTER) showd = !showd;
        else if (k == '+' || k == '-') {
            real cx = xmin + dx * tx, half = (xmax - xmin) / 2 * (k == '+' ? 0.5L : 2);
            xmin = cx - half; xmax = cx + half; tx = GX / 2; recalc = 1;
        }
    }
}

/* ---------------- menus ---------------- */
static const char *const home_items[] = {
    "Derivatives", "Using Derivatives", "Limits & Continuity", "Integrals", "Using Integrals",
    "Differential Equations", "Graph & Trace", "Calculator", "Algebra Toolbox", "Notes by Topic",
    "Themes & Settings", "Credits",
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
    big((W - 16 * 4) / 2, 30, "KIRK", C_GOLD);
    fill(60, 64, W - 120, 1, C_HDR);
    center(72, "Design", C_DIM);
    center(88, "Wyatt Lux", C_TEXT);
    center(106, "Made exclusively for", C_DIM);
    center(122, "Calculus", C_CYAN);
    center(140, "First Beta Tester", C_DIM);
    center(156, "Lily Wollum", C_TEXT);
    fill(60, 178, W - 120, 1, C_HDR);
    center(186, "Installer: app_tools, commandblockguy", C_DIM);
    center(202, "CE C/C++ Toolchain   DejaVu Sans Mono", C_DIM);
    for (;;) {
        k = plat_key();
        if (k == K_QUIT) return -2;
        if (k == K_CLEAR || k == K_LEFT || k == K_ENTER) return 0;
    }
}

static int preset_index(void)
{
    int i;
    for (i = 0; i < NPRE; i++)
        if (presets[i].bg == th[0] && presets[i].acc == th[1] && presets[i].sel == th[2]) return i;
    return -1;
}

static void theme_row(int row, int sel, const char *label, const char *value)
{
    int y = ROW_Y(1 + row), on = row == sel;
    uint16_t bg = on ? C_SEL : C_BG;
    fill(0, y, W, 16, bg);
    text(4, y, label, on ? C_WHITE : C_TEXT, bg);
    text(124, y, "<", on ? C_WHITE : C_DIM, bg);
    text(140, y, value, on ? C_WHITE : C_GOLD, bg);
    text(W - 12, y, ">", on ? C_WHITE : C_DIM, bg);
}

static int themes(void)
{
    int sel = 0, k, p;
    unsigned char was[NSET];
    memcpy(was, th, NSET);
    for (;;) {
        apply_theme();
        p = preset_index();
        frame("Themes & Settings", 0, "up/down: row  left/right: change");
        theme_row(0, sel, "Preset", p < 0 ? "Custom" : presets[p].name);
        theme_row(1, sel, "Background", bgs[th[0]].name);
        theme_row(2, sel, "Accent", accents[th[1]].name);
        theme_row(3, sel, "Highlight", sels[th[2]].name);
        theme_row(4, sel, "Decimals", g_names[th[3]]);
        fill(8, ROW_Y(7) - 6, W - 16, 1, C_HDR);
        text(4, ROW_Y(7), "f'(x), simplified", C_GOLD, C_BG);
        text(4, ROW_Y(8), "f(x) =", C_TEXT, C_BG);
        fill(WIDE_X - 4, ROW_Y(8), W - WIDE_X + 4, 16, C_BOX);
        text(WIDE_X, ROW_Y(8), "x^3-3x", C_TEXT, C_BOX);
        text(4, ROW_Y(9), "f'(x) =", C_DIM, C_BG);
        text(116, ROW_Y(9), "3x" G_SQ " - 3", C_GREEN, C_BG);
        text(4, ROW_Y(10), "Table lines look like this", C_CYAN, C_BG);
        text(4, ROW_Y(11), "enter or clear: save and go back", C_DIM, C_BG);
        k = plat_key();
        if (k == K_QUIT || k == K_CLEAR || k == K_ENTER) {
            if (memcmp(was, th, NSET)) plat_save(th);
            return k == K_QUIT ? -2 : 0;
        }
        if (k == K_UP) sel = (sel + 4) % 5;
        else if (k == K_DOWN) sel = (sel + 1) % 5;
        else if (k == K_LEFT || k == K_RIGHT) {
            int d = k == K_RIGHT ? 1 : -1;
            if (sel == 0) {
                p = p < 0 ? (d > 0 ? 0 : NPRE - 1) : (p + d + NPRE) % NPRE;
                th[0] = presets[p].bg; th[1] = presets[p].acc; th[2] = presets[p].sel;
            } else if (sel == 1) th[0] = (unsigned char)((th[0] + d + NBG) % NBG);
            else if (sel == 2) th[1] = (unsigned char)((th[1] + d + NACC) % NACC);
            else if (sel == 3) th[2] = (unsigned char)((th[2] + d + NSEL) % NSEL);
            else th[3] = (unsigned char)((th[3] + d + 3) % 3);
        }
    }
}

/* Notes are locked until the right code is typed (once per run of the app) */
static int notes_open;
static int unlock(void)
{
    char shown[12];
    int n = 0, k, wrong = 0;
    long v = 0;
    for (;;) {
        int i;
        frame("Notes by Topic", 0, "enter: unlock    clear: back");
        text(4, ROW_Y(2), "Locked", C_GOLD, C_BG);
        text(4, ROW_Y(4), "Password", C_TEXT, C_BG);
        fill(WIDE_X - 4, ROW_Y(4), W - WIDE_X + 4, 16, C_SEL);
        for (i = 0; i < n; i++) shown[i] = '*';
        shown[n] = '_'; shown[n + 1] = 0;
        text(WIDE_X, ROW_Y(4), shown, C_WHITE, C_SEL);
        if (wrong) text(4, ROW_Y(6), "Wrong password", C_RED, C_BG);
        k = plat_key();
        if (k == K_QUIT) return -2;
        if (k == K_LEFT) return 0;
        if (k == K_CLEAR) { if (n == 0) return 0; n = 0; v = 0; wrong = 0; continue; }
        if (k == K_DEL) { if (n > 0) { n--; v /= 10; } continue; }
        if (k == K_ENTER) {
            if (n == 4 && v == 0x539) { notes_open = 1; return 1; }
            n = 0; v = 0; wrong = 1;
            continue;
        }
        if (k >= '0' && k <= '9' && n < 8) { v = v * 10 + (k - '0'); n++; wrong = 0; }
    }
}

static int doc_menu(void)
{
    int sel = 0, r;
    if (!notes_open && (r = unlock()) <= 0) return r;
    for (;;) {
        r = list("Notes by Topic", "enter: open    clear: back", doc_item, 0, doc_count, &sel, 0);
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
        if (calc_run(c) == -2) return -2;
    }
}

extern const Calc graph_calc;
void app_run(void)
{
    int sel = 0, r;
    memset(th, 0, NSET);
    plat_load(th);
    apply_theme();
    for (;;) {
        r = list("KIRK", "arrows + enter, or 1-9   clear: quit", home_item, 0, 12, &sel, 1);
        if (r < 0) return;
        if (r < 6) r = calc_menu(&categories[r]);
        else if (r == 6) r = calc_run(&graph_calc);
        else if (r == 7) r = calc_run(&calculator_calc);
        else if (r == 8) r = calc_menu(&categories[6]);
        else if (r == 9) r = doc_menu();
        else if (r == 10) r = themes();
        else r = credits();
        if (r == -2) return;
    }
}
