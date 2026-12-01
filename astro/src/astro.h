#ifndef ASTRO_H
#define ASTRO_H
#include <stdint.h>

typedef long double real;

/* ---- platform layer (calc: main.c, PC test build: native/host.c) ---- */
#ifdef ASTRO_HOST
extern uint16_t host_fb[320 * 240];
#define FB host_fb
#else
#define FB ((uint16_t *)0xD40000) /* LCD memory, 320x240, 16 bits per pixel */
#endif
int plat_key(void); /* blocks until a key, returns a K_ code or an ASCII char */

enum { K_UP = 1, K_DOWN, K_LEFT, K_RIGHT, K_ENTER, K_CLEAR, K_DEL, K_QUIT };
/* digits, '.', '-' and 'E' are returned as their ASCII characters */

/* ---- content ---- */
typedef struct {
    const char *title;
    const char *text;      /* nlines strings back to back, first char = style */
    uint16_t nlines;
    uint8_t group;         /* 0 = DSO, 1 = topic, 2 = reference */
} Doc;
extern const Doc docs[];
extern const unsigned char doc_count;
extern const char *const quiz_data;
extern const unsigned char quiz_count;
extern const unsigned char font8x16[95][16];

/* ---- calculators ---- */
#define MAXF 4
typedef struct {
    const char *name;
    const char *formula;
    const char *hint;
    uint8_t nin, nout;
    const char *in[MAXF];
    const char *def[MAXF];   /* default text for each input, or 0 */
    const char *out[MAXF];
    void (*fn)(const real *in, real *out);
} Calc;
typedef struct {
    const char *name;
    const Calc *calcs;
    uint8_t n;
} Category;
extern const Category categories[];
#define NCAT 4

/* ---- numbers ---- */
int num_parse(const char *s, real *out);  /* 1 if s is a complete number */
void num_format(real x, char *buf);       /* up to 13 chars + NUL */

void app_run(void);
#endif
