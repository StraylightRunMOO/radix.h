#include "radix.h"
#include <inttypes.h>
#include <stdio.h>

int main(void) {
    const char expr[] = "2.54e-2*length";
    radix_decimal literal;
    radix_ratio scale;
    double value;
    char formatted[RADIX_FORMAT_CAP];

    if (radix_scan(expr, sizeof(expr)-1, &literal) != RADIX_OK ||
        radix_decimal_ratio(&literal, &scale) != RADIX_OK ||
        radix_decimal_f64(&literal, &value) != RADIX_OK ||
        radix_format_f64(value, formatted, sizeof(formatted), NULL) != RADIX_OK) {
        return 1;
    }

    printf("literal: %.*s\n", (int)literal.length, literal.text);
    printf("exact: %" PRIu64 "/%" PRIu64 "\n", scale.numerator, scale.denominator);
    printf("binary64 round-trip: %s\n", formatted);
    printf("remaining: %s\n", expr+literal.length);
    return 0;
}
