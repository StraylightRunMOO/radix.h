#include "radix.h"
#include <stdio.h>
#include <inttypes.h>

int main(void) {
    const char text[] = "2.54 - 0.125i";
    radix_complex_decimal decimal;
    sl_complex64 z; /* same type as radix_complex64 */
    sl_ratio64 im;
    char buf[RADIX_COMPLEX_FORMAT_CAP];
    if (radix_scan_complex_full(text,sizeof(text)-1u,&decimal)!=RADIX_OK ||
        radix_complex_decimal_c64(&decimal,&z)!=RADIX_OK ||
        radix_decimal_ratio(&decimal.im.magnitude,&im)!=RADIX_OK ||
        radix_format_c64(z,buf,sizeof(buf),NULL)!=RADIX_OK) return 1;
    im.negative=(uint8_t)decimal.im.negative;
    printf("imaginary coefficient: %s%" PRIu64 "/%" PRIu64 "\n",
           im.negative?"-":"",im.numerator,im.denominator);
    printf("complex round trip: %s\n",buf);
    printf("complex binary64 storage: %zu bytes\n",sl_dtype_size(SL_DTYPE_COMPLEX_F64));
    return 0;
}
