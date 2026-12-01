#include "kit.h"
#include "chem.h"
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

static unsigned char th[NSET];                 /* background, accent, highlight, sig figs */
static uint16_t c_bg, c_hdr, c_ftr, c_box, c_text, c_dim, c_gold, c_hacc, c_green, c_cyan, c_red, c_sel, c_axis;

static void apply_theme(void)
{
    const Bg *b;
    if (th[0] >= NBG) th[0] = 0;
    if (th[1] >= NACC) th[1] = 0;
    if (th[2] >= NSEL) th[2] = 0;
    b = &bgs[th[0]];
    c_bg = b->bg; c_hdr = b->hdr; c_ftr = b->ftr; c_box = b->box; c_text = b->text; c_dim = b->dim;
    c_green = b->good; c_cyan = b->info; c_red = b->bad; c_axis = b->axis;
    c_hacc = accents[th[1]].bright;
    c_gold = b->light ? accents[th[1]].dark : accents[th[1]].bright;
    c_sel = sels[th[2]].bright;
    if (th[3] < 3 || th[3] > 6) th[3] = 4;
    kit_sig = th[3];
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
                big(8, 28, "AVOCADO", C_GOLD);
                text(140, 30, "AP Chemistry", C_TEXT, C_BG);
                text(140, 46, "6.022E23 tools per mol", C_DIM, C_BG);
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

static void draw_lines(const char *ln, int first, int count)
{
    int i;
    ln = nth_line(ln, first);
    for (i = 0; i < ROWS && i < count; i++) {
        uint16_t c = C_TEXT;
        if (ln[0] == '#') c = C_GOLD;
        else if (ln[0] == '|') c = C_CYAN;
        else if (ln[0] == '>') c = C_GREEN;
        if (ln[0] == '#') fill(4, ROW_Y(i) + 15, 8 * slen(ln + 1), 1, C_HDR);
        mtext(4, ROW_Y(i), ln + 1, c, C_BG);
        ln += strlen(ln) + 1;
    }
}

/* one review problem: the question first, [enter] reveals the answer */
static int review_view(const Review *r)
{
    int shown = r->qlines, page = 0, pages, k;
    char cnt[12];
    for (;;) {
        pages = (shown + ROWS - 1) / ROWS;
        counter(cnt, page + 1, pages);
        frame(r->title, cnt, shown < r->nlines ? "enter: show answer   clear: back"
                                              : "arrows: page    clear: back");
        draw_lines(r->text, page * ROWS, shown - page * ROWS);
        k = plat_key();
        if (k == K_ENTER && shown < r->nlines) { shown = r->nlines; page = r->nlines <= ROWS ? 0 : (r->qlines + ROWS - 1) / ROWS; }
        else if (k == K_DOWN || k == K_RIGHT || k == K_ENTER) { if (page < pages - 1) page++; }
        else if (k == K_UP || k == K_LEFT) { if (page > 0) page--; else if (k == K_LEFT) return 0; }
        else if (k == K_CLEAR) return 0;
        else if (k == K_QUIT) return -2;
    }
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
    {
        int x = x0;
        for (; *s; s++, x += 8) {
            char ch = *s;
            if (c->type[i] == T_FORM) { if (ch == '>') ch = C_ARROWCH; else if (ch == '*') ch = C_DOT; }
            chr(x, y, ch, selected ? C_WHITE : C_TEXT, bg);
        }
        if (selected) chr(x, y, '_', C_HACC, bg);
    }
}

/* shows a pending [2nd] or [alpha] in the title bar */
static void shift_badge(void)
{
    static const char *const nm[4] = {"", "2nd", " A ", " a "};
    fill(W - 36, 2, 34, 18, kit_shift ? C_HACC : C_HDR);
    if (kit_shift) text(W - 32, 3, nm[kit_shift], C_HDR, C_HACC);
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
        } else if (c->type[i] == T_FORM) {
            if (!*b) { if (!(c->flags & F_BLANKOK)) return 0; in.blank[i] = 1; }
        } else if (!*b && (c->flags & F_BLANKOK)) {
            in.blank[i] = 1;                    /* an optional list left empty */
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

static void out_line(int row, const char *l, int truncated)
{
    const char *tab = strchr(l, '\t');
    int y = ROW_Y(row), tight = 0;
    char lab[44];
    if (truncated) { text(4, y, "more lines: press [graph] to see all", C_DIM, C_BG); return; }
    if (!tab) { tab = strchr(l, '\v'); tight = 1; }
    if (tab) {
        int n = (int)(tab - l), col;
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
        else if (k == K_CLEAR || k == K_VIEW) return 0;
    }
}

static int last_overflow;
static void calc_results(const Calc *c, int run)
{
    int row = 3 + c->nin, room = ROWS - row, i, ok;
    fill(0, ROW_Y(row), W, 16 * room, C_BG);
    last_overflow = 0;
    ok = calc_inputs(c);
    if (!ok) { text(4, ROW_Y(row), "...", C_DIM, C_BG); return; }
    if (!run) { text(4, ROW_Y(row), "Press enter to work it out", C_DIM, C_BG); return; }
    if (c->flags & F_ONENTER) text(4, ROW_Y(row), "Working...", C_DIM, C_BG);
    out.n = 0; out.pos = 0;
    c->fn(&in, &out);
    fill(0, ROW_Y(row), W, 16, C_BG);
    last_overflow = out.n > room;
    for (i = 0; i < out.n && i < room; i++) out_line(row + i, out.line[i], last_overflow && i == room - 1);
}

static void calc_draw(const Calc *c, int sel, int live)
{
    int i;
    frame(c->name, 0, live ? "enter:next  del  clear:back" : "enter:solve  del  clear:back");
    mtext(4, ROW_Y(0), c->formula, C_GOLD, C_BG);
    if (c->hint) text(4, ROW_Y(1), c->hint, C_DIM, C_BG);
    for (i = 0; i < c->nin; i++) calc_field(c, i, i == sel);
}

static void add_ch(char *b, int max, char ch)
{
    int n = slen(b);
    if (n < max) { b[n] = ch; b[n + 1] = 0; }
}

static void add_str(char *b, int max, const char *s)
{
    if (slen(b) + slen(s) <= max) strcat(b, s);
}

static int calc_run(const Calc *c)
{
    int sel = 0, i, k, n, live = !(c->flags & F_ONENTER);
    unsigned fresh = 0;          /* boxes still holding their default: the first key typed replaces it */
    kit_shift = 0;
    for (i = 0; i < c->nin; i++) {
        bufs[i][0] = 0;
        if (c->def[i]) { strcpy(bufs[i], c->def[i]); fresh |= 1u << i; }
    }
    calc_draw(c, sel, live);
    calc_results(c, live);
    for (;;) {
        char *b = bufs[sel];
        int old = sel, t = c->type[sel], max = t == T_NUM ? NUM_MAX : NBUF, edited = 1;
        k = plat_key();
        n = slen(b);
        if (k == K_QUIT) return -2;
        if (k == K_LEFT) return 0;
        if (k == K_VIEW) {
            if (last_overflow) {
                int keep = out.n;
                if (view_lines(c->name) == -2) return -2;
                calc_draw(c, sel, live);
                {   /* redraw the results that were on screen without recomputing them */
                    int row = 3 + c->nin, room = ROWS - row, j;
                    out.n = keep;
                    for (j = 0; j < out.n && j < room; j++) out_line(row + j, out.line[j], j == room - 1);
                }
            }
            continue;
        }
        shift_badge();
        if (k == K_SHIFT) continue;
        if (fresh & (1u << sel)) {
            if (k == K_DEL) fresh &= ~(1u << sel);
            else if (k != K_UP && k != K_DOWN && k != K_ENTER && k != K_CLEAR && k != K_RIGHT && k != K_VIEW) {
                fresh &= ~(1u << sel);
                b[0] = 0; n = 0;
            }
        }
        if (k == K_UP) { sel = (sel + c->nin - 1) % c->nin; edited = 0; }
        else if (k == K_DOWN || k == K_ENTER) { sel = (sel + 1) % c->nin; edited = 0; }
        else if (k == K_CLEAR) { if (n == 0) return 0; b[0] = 0; }
        else if (k == K_DEL) {
            if (n >= 4 && !strcmp(b + n - 4, "log(")) b[n - 4] = 0;
            else if (n >= 3 && !strcmp(b + n - 3, "ln(")) b[n - 3] = 0;
            else if (n > 0) b[--n] = 0;
            n = slen(b);
            if (n > 0 && b[n - 1] == C_SQRT) b[n - 1] = 0;
        }
        else if (t == T_FORM && ((k >= 'A' && k <= 'Z') || (k >= 'a' && k <= 'z') || k == ' ' || k == '>' ||
                                 (k >= '0' && k <= '9') || k == '(' || k == ')' || k == '+' || k == '*' || k == '.' || k == '-'))
            add_ch(b, max, (char)k);
        else if (t == T_FORM) continue;
        else if (k == 'E') add_ch(b, max, 'E');
        else if (k == K_LOG) add_str(b, max, "log(");
        else if (k == K_LN) add_str(b, max, "ln(");
        else if (k == K_TENX) add_str(b, max, "10^(");
        else if (k == K_EXP) add_str(b, max, "e^(");
        else if (k == K_ECONST) add_ch(b, max, 'e');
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

/* ---------------- menus ---------------- */
static const char *const home_items[] = {
    "Unit 1: Atoms & Moles", "Unit 2: Bonding & Shapes", "Unit 3: Gases, Solutions, Light",
    "Unit 4: Reactions", "Unit 5: Kinetics", "Unit 6: Thermochemistry", "Unit 7: Equilibrium",
    "Unit 8: Acids & Bases", "Unit 9: Thermo & Electrochem", "Toolbox: sig figs, units",
    "Periodic Table", "Calculator", "Notes by Unit", "Practice Problems", "Themes & Settings", "Credits",
};
#define NHOME 16

static const char *home_item(int i, const void *ctx) { (void)ctx; return home_items[i]; }
static const char *calc_item(int i, const void *ctx) { return ((const Category *)ctx)->calcs[i].name; }
static const char *doc_item(int i, const void *ctx) { (void)ctx; return docs[i].title; }
static const char *review_item(int i, const void *ctx)
{
    const char *t = reviews[i].title;      /* "12. End behavior" -> "End behavior" (the list numbers it) */
    const char *d = strchr(t, '.');
    (void)ctx;
    return (d && d - t < 3) ? d + 2 : t;
}

static void center(int y, const char *s, uint16_t c)
{
    text((W - 8 * slen(s)) / 2, y, s, c, C_BG);
}

static int credits(void)
{
    int k;
    frame("Credits", 0, "clear: back");
    big((W - 16 * 7) / 2, 34, "AVOCADO", C_GOLD);
    fill(60, 72, W - 120, 1, C_HDR);
    center(84, "Design", C_DIM);
    center(100, "Wyatt Lux", C_TEXT);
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
    char sf[4] = {0, 0, 0, 0};
    memcpy(was, th, NSET);
    for (;;) {
        apply_theme();
        p = preset_index();
        frame("Themes & Settings", 0, "up/down: row  left/right: change");
        theme_row(0, sel, "Preset", p < 0 ? "Custom" : presets[p].name);
        theme_row(1, sel, "Background", bgs[th[0]].name);
        theme_row(2, sel, "Accent", accents[th[1]].name);
        theme_row(3, sel, "Highlight", sels[th[2]].name);
        sf[0] = (char)('0' + th[3]);
        theme_row(4, sel, "Sig figs", sf);
        fill(8, ROW_Y(7) - 4, W - 16, 1, C_HDR);
        text(4, ROW_Y(7), "Preview", C_DIM, C_BG);
        text(4, ROW_Y(8), "PV = nRT", C_GOLD, C_BG);
        text(4, ROW_Y(9), "T (K)", C_TEXT, C_BG);
        fill(NUM_X - 4, ROW_Y(9), W - NUM_X + 4, 16, C_BOX);
        text(NUM_X, ROW_Y(9), "298", C_TEXT, C_BOX);
        {
            char t[24];
            sig_fmtn(0.0821456789L * 298, th[3], t);
            text(4, ROW_Y(10), "P", C_DIM, C_BG);
            text(116, ROW_Y(10), t, C_GREEN, C_BG);
            text(116 + 8 * slen(t), ROW_Y(10), " atm", C_GREEN, C_BG);
        }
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
            else th[3] = (unsigned char)(3 + (th[3] - 3 + d + 4) % 4);
        }
    }
}

/* ---------------- periodic table ---------------- */
static const uint16_t kind_col[10] = {
    RGB(176, 58, 58), RGB(196, 116, 36), RGB(112, 92, 168), RGB(56, 118, 150), RGB(48, 132, 104),
    RGB(62, 140, 62), RGB(28, 136, 140), RGB(84, 84, 184), RGB(164, 72, 132), RGB(132, 64, 112),
};
#define PT_X 7
#define PT_CW 17
static int pt_y(int row) { return row <= 7 ? 26 + 16 * (row - 1) : 142 + 16 * (row - 8); }

static void pt_cell(int z, int on)
{
    int row, col, x, y;
    uint16_t bg;
    el_pos(z, &row, &col);
    x = PT_X + PT_CW * (col - 1); y = pt_y(row);
    bg = on ? C_WHITE : kind_col[el_kind(z)];
    fill(x, y, PT_CW - 1, 15, bg);
    if (el_sym[z][1]) {
        /* two letters squeezed into 16 px: draw the second one 7 px over */
        chr(x, y - 1, el_sym[z][0], on ? RGB(0, 0, 0) : C_WHITE, bg);
        chr(x + 8, y - 1, el_sym[z][1], on ? RGB(0, 0, 0) : C_WHITE, bg);
    } else chr(x + 4, y - 1, el_sym[z][0], on ? RGB(0, 0, 0) : C_WHITE, bg);
}

static void pt_info(int z)
{
    char t[64], m[16];
    int row, col;
    fill(0, 176, W, 46, C_BG);
    el_pos(z, &row, &col);
    put_int(t, z);
    strcat(t, " "); strcat(t, el_sym[z]); strcat(t, "  "); strcat(t, el_name[z]);
    text(4, 176, t, C_GOLD, C_BG);
    if (el_mass(z) > 0) { sig_fmtn(el_mass(z), 6, m); strcpy(t, m); strcat(t, " g/mol"); }
    else strcpy(t, "no AP mass");
    text(W - 4 - 8 * slen(t), 176, t, C_GREEN, C_BG);
    econfig_str(z, 0, 1, t, 30);
    text(4, 191, t, C_TEXT, C_BG);
    if (el_en(z) > 0) { strcpy(t, "EN "); sig_fmtn(el_en(z), 3, m); strcat(t, m); text(W - 4 - 8 * slen(t), 191, t, C_CYAN, C_BG); }
    strcpy(t, el_kind_name[el_kind(z)]);
    if (row <= 7) { strcat(t, ", group "); put_int(t + strlen(t), col); }
    text(4, 206, t, C_DIM, C_BG);
}

static int pt_find(int row, int col)
{
    int z, r, c;
    for (z = 1; z <= NEL; z++) { el_pos(z, &r, &c); if (r == row && c == col) return z; }
    return 0;
}

static int pt_detail(int z)
{
    char t[96], m[16];
    int row, col;
    uint8_t occ[NORB];
    int i, nmax = 0, val = 0;
    out.n = 0; out.pos = 0;
    el_pos(z, &row, &col);
#define OL(str) do { if (out.n < OUTL) { strncpy(out.line[out.n], str, 43); out.line[out.n][43] = 0; out.n++; } } while (0)
    strcpy(t, el_name[z]); strcat(t, "\t"); strcat(t, el_sym[z]); OL(t);
    strcpy(t, "Atomic number\t"); put_int(t + strlen(t), z); OL(t);
    strcpy(t, "Molar mass\t");
    if (el_mass(z) > 0) { sig_fmtn(el_mass(z), 6, m); strcat(t, m); strcat(t, " g/mol"); } else strcat(t, "not on AP table");
    OL(t);
    strcpy(t, "Electronegativity\t");
    if (el_en(z) > 0) { sig_fmtn(el_en(z), 3, m); strcat(t, m); } else strcat(t, "none listed");
    OL(t);
    strcpy(t, "Type\t"); strcat(t, el_kind_name[el_kind(z)]); OL(t);
    strcpy(t, "Period\t"); put_int(t + strlen(t), row > 7 ? row - 2 : row);
    if (row <= 7) { strcat(t, ", group "); put_int(t + strlen(t), col); }
    OL(t);
    econfig(z, 0, occ);
    for (i = 0; i < NORB; i++) if (occ[i] && orb_name[i][0] - '0' > nmax) nmax = orb_name[i][0] - '0';
    for (i = 0; i < NORB; i++) if (orb_name[i][0] - '0' == nmax && (orb_name[i][1] == 's' || orb_name[i][1] == 'p')) val += occ[i];
    strcpy(t, "Valence e-\t"); put_int(t + strlen(t), val); OL(t);
    OL(" ");
    OL("Electron configuration:");
    econfig_str(z, 0, 1, t, 39); strcpy(m, "  "); OL(t);
    econfig_str(z, 0, 0, t, sizeof t);
    {   /* the full one can be long: wrap at spaces */
        const char *p = t;
        while (*p) {
            char ln[44];
            int n = (int)strlen(p), cut = n > 38 ? 38 : n;
            if (n > 38) while (cut > 0 && p[cut] != ' ') cut--;
            if (cut <= 0) cut = n > 38 ? 38 : n;
            ln[0] = ' '; ln[1] = ' ';
            memcpy(ln + 2, p, (size_t)cut); ln[cut + 2] = 0;
            OL(ln);
            p += cut; while (*p == ' ') p++;
        }
    }
#undef OL
    return view_lines(el_name[z]);
}

static int ptable(void)
{
    static int z = 6;
    int k, z2, row, col, i;
    for (;;) {
        frame("Periodic Table", "AP masses", "arrows: move  enter: details  clear");
        for (i = 1; i <= NEL; i++) pt_cell(i, i == z);
        text(PT_X + PT_CW * 2, pt_y(6) - 1, "*", C_DIM, C_BG);
        pt_info(z);
        for (;;) {
            k = plat_key();
            if (k == K_QUIT) return -2;
            if (k == K_CLEAR) return 0;
            if (k == K_ENTER) { if (pt_detail(z) == -2) return -2; break; }
            el_pos(z, &row, &col);
            z2 = 0;
            if (k == K_LEFT || k == K_RIGHT) {
                int d = k == K_RIGHT ? 1 : -1, c = col;
                for (i = 0; i < 18 && !z2; i++) { c += d; if (c < 1) c = 18; if (c > 18) c = 1; z2 = pt_find(row, c); }
            } else if (k == K_UP || k == K_DOWN) {
                int r = row, d = k == K_DOWN ? 1 : -1, tries;
                for (tries = 0; tries < 9 && !z2; tries++) {
                    int dc;
                    r += d; if (r < 1) r = 9; if (r > 9) r = 1;
                    for (dc = 0; dc < 18 && !z2; dc++) { z2 = pt_find(r, col + dc); if (!z2 && dc) z2 = pt_find(r, col - dc); }
                }
            }
            if (z2 && z2 != z) { pt_cell(z, 0); z = z2; pt_cell(z, 1); pt_info(z); }
        }
    }
}

static int review_menu(void)
{
    int sel = 0, r;
    for (;;) {
        r = list("Practice Problems", "enter: open    clear: back", review_item, 0, review_count, &sel, 0);
        if (r < 0) return r;
        if (review_view(&reviews[r]) == -2) return -2;
    }
}

static int doc_menu(void)
{
    int sel = 0, r;
    for (;;) {
        r = list("Notes by Unit", "enter: open    clear: back", doc_item, 0, doc_count, &sel, 0);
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

void app_run(void)
{
    int sel = 0, r;
    th[0] = th[1] = th[2] = 0; th[3] = 4;
    plat_load(th);
    apply_theme();
    for (;;) {
        r = list("AVOCADO", "arrows + enter, or 1-9   clear: quit", home_item, 0, NHOME, &sel, 1);
        if (r < 0) return;
        if (r < NCAT) r = calc_menu(&categories[r]);
        else if (r == 10) r = ptable();
        else if (r == 11) r = calc_run(&calculator_calc);
        else if (r == 12) r = doc_menu();
        else if (r == 13) r = review_menu();
        else if (r == 14) r = themes();
        else r = credits();
        if (r == -2) return;
    }
}
