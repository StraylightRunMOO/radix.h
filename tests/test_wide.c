#include "radix_wide.h"
#include "radix_batch.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    sl_u128 u={0,0},v;sl_i128 i={0,0},j;
    char b[RADIX_WIDE_FORMAT_CAP];size_t n;unsigned base,k;
    uint64_t rng=UINT64_C(0x123456789abcdef);
    const char *max="340282366920938463463374607431768211455";
    const char *min="-170141183460469231731687303715884105728";
    radix_span spans[]={{"1.25",4},{"oops",4},{"1e999",5},{"-1e-999",7}};
    double out[]={0.0,42.0,0.0,1.0};float f[]={0.0f,42.0f,0.0f,1.0f};
    radix_status st[4];
    CHECK(radix_parse_u128(max,strlen(max),10,&u)==RADIX_OK&&u.lo==UINT64_MAX&&u.hi==UINT64_MAX);
    CHECK(radix_parse_u128("340282366920938463463374607431768211456",39,10,&u)==RADIX_OVERFLOW&&u.hi==UINT64_MAX);
    CHECK(radix_format_u128(u,10,b,sizeof b,&n)==RADIX_OK&&strcmp(b,max)==0);
    CHECK(radix_format_u128(u,2,NULL,0,&n)==RADIX_BUFFER&&n==128);
    CHECK(radix_parse_i128(min,strlen(min),10,&i)==RADIX_OK&&i.lo==0&&i.hi==(UINT64_C(1)<<63));
    CHECK(radix_format_i128(i,10,b,sizeof b,&n)==RADIX_OK&&strcmp(b,min)==0);
    CHECK(radix_parse_i128(min+1,strlen(min)-1,10,&i)==RADIX_OVERFLOW&&i.hi==(UINT64_C(1)<<63));
    CHECK(radix_parse_i128("-170141183460469231731687303715884105729",40,10,&i)==RADIX_OVERFLOW);
    CHECK(radix_parse_u128("-1",2,10,&u)==RADIX_INVALID);
    for(base=2;base<=36;base++)for(k=0;k<250;k++) {
        rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;u.lo=rng;
        rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;u.hi=rng;
        CHECK(radix_format_u128(u,base,b,sizeof b,&n)==RADIX_OK);
        CHECK(radix_parse_u128(b,n,base,&v)==RADIX_OK&&u.lo==v.lo&&u.hi==v.hi);
        i.lo=u.lo;i.hi=u.hi;
        CHECK(radix_format_i128(i,base,b,sizeof b,&n)==RADIX_OK);
        CHECK(radix_parse_i128(b,n,base,&j)==RADIX_OK&&i.lo==j.lo&&i.hi==j.hi);
    }
    CHECK(radix_parse_f64_batch(spans,4,out,st)==RADIX_OK);
    CHECK(st[0]==RADIX_OK&&out[0]==1.25&&st[1]==RADIX_INVALID&&out[1]==42.0);
    CHECK(st[2]==RADIX_OVERFLOW&&isinf(out[2])&&st[3]==RADIX_UNDERFLOW&&out[3]==0.0&&signbit(out[3]));
    CHECK(radix_parse_f32_batch(spans,4,f,st)==RADIX_OK);
    CHECK(st[0]==RADIX_OK&&f[0]==1.25f&&st[1]==RADIX_INVALID&&f[1]==42.0f);
    CHECK(st[2]==RADIX_OVERFLOW&&isinf(f[2])&&st[3]==RADIX_UNDERFLOW&&f[3]==0.0f&&signbit(f[3]));
    puts("wide integer extrema and 17,500 round trips; batch range/syntax passed");return 0;
}
