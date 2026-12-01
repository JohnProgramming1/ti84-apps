/* All calculators live in one translation unit so the category table can size itself. */
#include "out.h"
#include "calcs_a.h"
#include "calcs_b.h"

#define CNT(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const Category categories[NCAT] = {
    {"Algebra", algebra, CNT(algebra)},
    {"Lines & Points", lines, CNT(lines)},
    {"Sequences & Series", sequences, CNT(sequences)},
    {"Rational Expressions", rational, CNT(rational)},
    {"Triangles & Trig", trig, CNT(trig)},
    {"Statistics", stats, CNT(stats)},
    {"Numbers & Money", numbers, CNT(numbers)},
};
