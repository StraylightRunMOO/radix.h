#include "radix.h"
#include <inttypes.h>
#include <stdio.h>

int main(void) {
    radix_decimal d;
    int64_t gain;
    const char text[] = "0.333333";
    if (radix_scan_full(text,sizeof(text)-1,&d) != RADIX_OK ||
        radix_decimal_q64(&d,16,&gain) != RADIX_OK) return 1;
    printf("Q16.16 raw: %" PRId64 ", represented value: %.9f\n",
           gain, (double)gain / 65536.0);
    return 0;
}
