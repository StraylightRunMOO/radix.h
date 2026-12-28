/* Numberwang-first include order; test_radix.c exercises Radix-first. */
#include "../third_party/numberwang/number_abi.h"
#include "radix.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); return 1; } } while (0)

int main(void) {
    sl_complex64 z;
    radix_complex32 a;
    sl_ratio64 q;
    radix_decimal d;
    sl_i128 integer = {UINT64_MAX, UINT64_MAX};
    uint64_t limbs[2];
    uint32_t k;
    static const size_t sizes[] = {0,1,1,1,2,2,4,4,8,8,16,16,2,2,4,8,8,16,24,8,4,4};
    CHECK(STRAYLIGHT_NUMBER_ABI_VERSION==1u);
    CHECK(radix_parse_c64("3+2i",4,&z)==RADIX_OK && z.re==3. && z.im==2.);
    CHECK(radix_parse_c32("i",1,&a)==RADIX_OK && a.im==1.f);
    CHECK(radix_scan_full("2.54",4,&d)==RADIX_OK);
    memset(&q,0xff,sizeof(q));
    CHECK(radix_decimal_ratio(&d,&q)==RADIX_OK && q.numerator==127 && q.denominator==50);
    CHECK(q.negative==0u);
    for(k=0;k<7u;++k) CHECK(q.reserved[k]==0u);
    memcpy(limbs,&integer,sizeof(limbs));
    CHECK(limbs[0]==UINT64_MAX && limbs[1]==UINT64_MAX);
    for(k=0;k<(uint32_t)(sizeof(sizes)/sizeof(sizes[0]));++k)
        CHECK(sl_dtype_size(k)==sizes[k]);
    CHECK(sl_dtype_size(UINT32_MAX)==0);
    puts("radix: common ABI layout, IDs, interop, include order passed");
    return 0;
}
