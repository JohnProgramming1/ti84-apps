/* PC test harness: runs the same app code with scripted keys, dumps screens,
   checks formulas against the worked problems in the study notes. */
#define _GNU_SOURCE
#include "../src/astro.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <setjmp.h>

uint16_t host_fb[320 * 240];
static const char *script;
static const char *outdir;
static jmp_buf done;
static int shot;

static void dump(const char *name)
{
    char path[256];
    snprintf(path, sizeof path, "%s/%s.ppm", outdir, name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n320 240\n255\n");
    for (int i = 0; i < 320 * 240; i++) {
        uint16_t c = host_fb[i];
        unsigned char rgb[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

/* script chars: u d l r e(enter) c(clear) x(del) q(quit) digits . - E ; and S = screenshot */
int plat_key(void)
{
    for (;;) {
        char ch = *script;
        if (!ch) longjmp(done, 1);
        script++;
        switch (ch) {
            case 'u': return K_UP;
            case 'd': return K_DOWN;
            case 'l': return K_LEFT;
            case 'r': return K_RIGHT;
            case 'e': return K_ENTER;
            case 'c': return K_CLEAR;
            case 'x': return K_DEL;
            case 'q': return K_QUIT;
            case 'S': { char n[16]; snprintf(n, sizeof n, "shot%02d", shot++); dump(n); break; }
            default: return ch;
        }
    }
}

static int fails;
static const Calc *find(const char *name)
{
    for (int c = 0; c < NCAT; c++)
        for (int i = 0; i < categories[c].n; i++)
            if (!strcmp(categories[c].calcs[i].name, name)) return &categories[c].calcs[i];
    printf("FAIL no calc named %s\n", name); fails++; return 0;
}
static void chk(const char *name, int oi, real expect, real tol, int nin, ...)
{
    const Calc *c = find(name);
    if (!c) return;
    real in[MAXF] = {0}, out[MAXF] = {0};
    __builtin_va_list ap; __builtin_va_start(ap, nin);
    for (int i = 0; i < nin; i++) in[i] = __builtin_va_arg(ap, double);
    __builtin_va_end(ap);
    if (nin != c->nin) { printf("FAIL %s: wrong input count\n", name); fails++; return; }
    c->fn(in, out);
    char s[32]; num_format(out[oi], s);
    int ok = fabsl(out[oi] - expect) <= fabsl(expect) * tol;
    if (!ok) fails++;
    printf("%s %-30s %-22s = %-12s (notes: %Lg)\n", ok ? "ok  " : "FAIL", name, c->out[oi], s, expect);
}
static void fmt(real x, const char *want)
{
    char s[32]; num_format(x, s);
    real back = 0; int p = num_parse(s, &back);
    int ok = !strcmp(s, want) && (strcmp(want, "---") == 0 || (p && fabsl(back - x) <= fabsl(x) * 1e-5L));
    if (!ok) { fails++; printf("FAIL format %Lg -> '%s' want '%s'\n", x, s, want); }
}

int main(int argc, char **argv)
{
    outdir = argc > 2 ? argv[2] : ".";
    if (argc > 1 && strcmp(argv[1], "check")) {
        script = argv[1];
        if (!setjmp(done)) app_run();
        dump("final");
        return 0;
    }
    /* ---- layout limits ---- */
    for (int c = 0; c < NCAT; c++)
        for (int i = 0; i < categories[c].n; i++) {
            const Calc *k = &categories[c].calcs[i];
            #define LIM(s, n, what) if ((s) && strlen(s) > (n)) { fails++; printf("FAIL too long (%s): %s\n", what, s); }
            LIM(k->name, 34, "name") LIM(k->formula, 39, "formula") LIM(k->hint, 39, "hint")
            if (2 + k->nin + 1 + k->nout > 11) { fails++; printf("FAIL too many rows: %s\n", k->name); }
            if (!k->nin || !k->nout || k->nin > MAXF || k->nout > MAXF) { fails++; printf("FAIL counts: %s\n", k->name); }
            for (int j = 0; j < k->nin; j++) { LIM(k->in[j], 23, "input") if (!k->in[j]) { fails++; printf("FAIL null in %s\n", k->name); } LIM(k->def[j], 13, "default") }
            for (int j = 0; j < k->nout; j++) { LIM(k->out[j], 23, "output") if (!k->out[j]) { fails++; printf("FAIL null out %s\n", k->name); } }
        }
    /* ---- worked problems from the notes ---- */
    chk("Wien: peak to temperature", 0, 5800, .01, 1, 500.0);
    chk("Luminosity from R and T", 0, 64, .001, 2, 2.0, 11544.0);
    chk("Radius from L and T", 0, 813, .01, 2, 1e5, 3600.0);
    chk("Temperature from L and R", 0, 3600, .01, 2, 1e5, 813.0);
    chk("Flux ratio from mags", 0, 1000, .001, 1, 7.5);
    chk("Mag difference from flux", 0, 7.5, .001, 1, 1000.0);
    chk("Distance modulus", 0, 1e4, .001, 3, 10.0, -5.0, 0.0);
    chk("Distance modulus", 0, 3980, .01, 3, 10.0, -5.0, 2.0);
    chk("Absolute magnitude", 0, -5, .001, 3, 10.0, 3981.07, 2.0);
    chk("Apparent magnitude", 0, 10, .001, 3, -5.0, 3981.07, 2.0);
    chk("Parallax", 0, 40, .001, 1, .025);
    chk("Parallax", 1, 130, .01, 1, .025);
    chk("Cepheid distance", 0, -4.05, .001, 3, 10.0, 20.0, 0.0);
    chk("Cepheid distance", 1, 6.5e5, .02, 3, 10.0, 20.0, 0.0);
    chk("RR Lyrae distance", 0, 1e4, .001, 2, 15.6, 0.0);
    chk("Type Ia supernova distance", 0, 100, .001, 2, 15.7, 0.0);
    chk("Redshift", 0, .0245, .01, 2, 656.3, 672.4);
    chk("Redshift", 1, 7360, .01, 2, 656.3, 672.4);
    chk("Hubble distance", 1, 105, .01, 2, .0245, 70.0);
    chk("Hubble time", 0, 13.4, .01, 1, 73.0);
    chk("Hubble constant", 0, 70, .01, 2, 3000.0, 43.0);
    chk("Kepler 3: total mass", 0, 10, .001, 2, 10.0, 10.0);
    chk("Kepler 3: period", 0, 10, .001, 2, 10.0, 10.0);
    chk("Kepler 3: semi-major axis", 0, 10, .001, 2, 10.0, 10.0);
    chk("Binary masses (edge-on SB2)", 0, 4.1, .02, 3, 50.0, 150.0, 5.0);
    chk("Binary masses (edge-on SB2)", 1, 3.1, .02, 3, 50.0, 150.0, 5.0);
    chk("Binary masses (edge-on SB2)", 2, 1.0, .04, 3, 50.0, 150.0, 5.0);
    chk("Binary masses (edge-on SB2)", 3, .0919, .01, 3, 50.0, 150.0, 5.0);
    chk("Enclosed mass (rotation)", 0, 9.0e10, .01, 2, 220.0, 8.0);
    chk("Eddington: minimum mass", 0, 79, .01, 1, 1e40);
    chk("Eddington luminosity", 0, 1.3e39, .04, 1, 10.0);
    chk("Tully-Fisher", 0, 16, .001, 2, 300.0, 150.0);
    chk("Tully-Fisher", 1, 3.0, .01, 2, 300.0, 150.0);
    chk("Main-sequence lifetime", 0, 3e7, .06, 1, 10.0);
    chk("Orbit period in a galaxy", 0, 610, .01, 2, 20.0, 200.0);
    chk("Proper motion", 0, 23.7, .001, 3, .1, 50.0, 30.0);
    chk("Proper motion", 1, 38, .01, 3, .1, 50.0, 30.0);
    chk("Bolometric mag from L", 0, -5.26, .001, 1, 1e4);
    chk("Luminosity from Mbol", 0, 1e4, .001, 1, -5.26);
    chk("Speed difference from delay", 0, 4e-16, .05, 2, 1.7, 130.0);
    chk("Schwarzschild radius", 0, 29.5, .001, 1, 10.0);
    chk("Chirp mass", 0, 1.186, .005, 2, 1.46, 1.27);
    chk("Circular + escape speed", 0, 29.8, .005, 2, 1.0, 1.0);        /* Earth's orbital speed */
    chk("Color index to temperature", 0, 5772, .02, 1, 0.65);          /* the Sun */
    chk("Photon energy", 0, 1.889, .001, 1, 656.3);
    chk("Extinction from reddening", 0, 7.44, .001, 2, 2.4, 3.1);
    chk("Small angle (size)", 0, 10, .001, 2, 1.0, 10.0);
    chk("Mass function (SB1)", 0, 1.036e-7L * 5 * 125000, .01, 2, 5.0, 50.0);
    chk("Tidal disruption radius", 0, 100, .001, 3, 1.0, 1e6, 1.0);
    chk("Star formation from H-alpha", 0, 7.9, .001, 1, 1e42);
    chk("Gas depletion time", 0, 1e8, .001, 2, 1e9, 10.0);
    chk("Ellipse: closest + farthest", 1, 1.5, .001, 2, 1.0, .5);
    /* ---- number formatting / parsing ---- */
    fmt(0, "0"); fmt(1, "1"); fmt(-4.05L, "-4.05"); fmt(10000, "10000"); fmt(3981.07L, "3981.07");
    fmt(645654, "645654"); fmt(1e8L, "100000000"); fmt(9.0014e10L, "9.0014E10"); fmt(0.0245L, "0.0245");
    fmt(0.001L, "0.001"); fmt(4.15e-16L, "4.15E-16"); fmt(999999.6L, "1000000"); fmt(123456789, "123457000");
    fmt(-1.26e39L, "-1.26E39"); fmt(1e-99L, "1E-99"); fmt(1e120L, "1E120"); fmt(0.999999999L, "1");
    fmt(1.0L / 0.0L, "---"); fmt(0.0L / 0.0L, "---"); fmt(2.5L, "2.5"); fmt(12.3456789L, "12.3457");
    { real v; const char *bad[] = {"", "-", ".", "1E", "1E-", "E5", "1.2.3", "--1", "1-", 0};
      for (int i = 0; bad[i]; i++) if (num_parse(bad[i], &v)) { fails++; printf("FAIL parse accepted '%s'\n", bad[i]); }
      if (!num_parse("-1.5E-3", &v) || fabsl(v + 0.0015L) > 1e-12L) { fails++; printf("FAIL parse -1.5E-3\n"); }
      if (!num_parse("1E40", &v) || fabsl(v / 1e40L - 1) > 1e-12L) { fails++; printf("FAIL parse 1E40\n"); }
      if (!num_parse("5.", &v) || v != 5) { fails++; printf("FAIL parse 5.\n"); } }
    /* ---- content ---- */
    int lines = 0;
    for (int i = 0; i < doc_count; i++) {
        const char *t = docs[i].text;
        for (int j = 0; j < docs[i].nlines; j++) { if (strlen(t) > 40 || !strchr("#|> ", t[0])) { fails++; printf("FAIL doc line: %s\n", t); } t += strlen(t) + 1; lines++; }
    }
    printf("%d docs, %d lines, %d quiz cards\n", doc_count, lines, quiz_count);
    printf(fails ? "\n%d FAILURES\n" : "\nall checks passed\n", fails);
    return fails != 0;
}
