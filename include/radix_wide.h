/* SPDX-License-Identifier: MIT. Optional portable 128-bit integer codec. */
#ifndef RADIX_WIDE_H
#define RADIX_WIDE_H
#include "radix.h"

/* Internal unsigned two's-complement negation, modulo 2^128. */
static inline sl_u128 radix_wide_neg_(sl_u128 x)
{
    sl_u128 r;
    r.lo=~x.lo+UINT64_C(1);r.hi=~x.hi+(r.lo==0);
    return r;
}
static inline radix_status radix_wide_magnitude_(const char *s,size_t n,
                                                  unsigned base,sl_u128 *out)
{
    uint32_t limb[4]={0,0,0,0};size_t i,j;
    if(!s||!n||base<2||base>36)return RADIX_INVALID;
    if(n>RADIX_MAX_TOKEN)return RADIX_LIMIT;
    for(i=0;i<n;i++) {
        unsigned d;unsigned char c=(unsigned char)s[i];uint64_t carry;
        if(c>='0'&&c<='9')d=(unsigned)(c-'0');
        else if(c>='a'&&c<='z')d=(unsigned)(c-'a')+10;
        else if(c>='A'&&c<='Z')d=(unsigned)(c-'A')+10;
        else return RADIX_INVALID;
        if(d>=base)return RADIX_INVALID;
        carry=d;
        for(j=0;j<4;j++) {
            uint64_t v=(uint64_t)limb[j]*base+carry;
            limb[j]=(uint32_t)v;carry=v>>32;
        }
        if(carry)return RADIX_OVERFLOW;
    }
    out->lo=(uint64_t)limb[0]|((uint64_t)limb[1]<<32);
    out->hi=(uint64_t)limb[2]|((uint64_t)limb[3]<<32);
    return RADIX_OK;
}
/* Full borrowed span, base 2..36, optional + (signed also accepts -).
 * Output is naturally aligned, disjoint from span, unchanged on error.
 * No allocations, locale, compiler extensions or shared mutable state. */
static inline radix_status radix_parse_u128(const char *s,size_t n,
                                              unsigned base,sl_u128 *out)
{
    if(!out||!s||!n)return RADIX_INVALID;
    if(n>RADIX_MAX_TOKEN)return RADIX_LIMIT;
    if(*s=='+'){++s;--n;}
    return radix_wide_magnitude_(s,n,base,out);
}
static inline radix_status radix_parse_i128(const char *s,size_t n,
                                              unsigned base,sl_i128 *out)
{
    sl_u128 x;int neg;radix_status rc;
    if(!out||!s||!n)return RADIX_INVALID;
    if(n>RADIX_MAX_TOKEN)return RADIX_LIMIT;
    neg=*s=='-';if(neg||*s=='+'){++s;--n;}
    rc=radix_wide_magnitude_(s,n,base,&x);
    if(rc!=RADIX_OK)return rc;
    if(x.hi>UINT64_C(0x8000000000000000)||
       (x.hi==UINT64_C(0x8000000000000000)&&(!neg||x.lo)))return RADIX_OVERFLOW;
    if(neg)x=radix_wide_neg_(x);
    out->lo=x.lo;out->hi=x.hi;return RADIX_OK;
}
#define RADIX_WIDE_FORMAT_CAP 130u
static inline radix_status radix_wide_format_(sl_u128 x,int neg,unsigned base,
                                               char *buf,size_t cap,size_t *written)
{
    const char digits[]="0123456789abcdefghijklmnopqrstuvwxyz";
    char tmp[129];size_t n=0,i;uint32_t limb[4];
    if(base<2||base>36||(!buf&&cap))return RADIX_INVALID;
    limb[0]=(uint32_t)x.lo;limb[1]=(uint32_t)(x.lo>>32);
    limb[2]=(uint32_t)x.hi;limb[3]=(uint32_t)(x.hi>>32);
    do {
        uint64_t rem=0;
        for(i=4;i>0;i--) {
            uint64_t v=(rem<<32)|limb[i-1];
            limb[i-1]=(uint32_t)(v/base);rem=v%base;
        }
        tmp[n++]=digits[rem];
    } while(limb[0]||limb[1]||limb[2]||limb[3]);
    if(neg)tmp[n++]='-';
    if(written)*written=n;
    if(cap<=n)return RADIX_BUFFER;
    for(i=0;i<n;i++)buf[i]=tmp[n-1-i];
    buf[n]='\0';return RADIX_OK;
}
/* Canonical lower-case digits, no prefix; signed values are two's-complement
 * bit patterns. Caller owns mutually disjoint buffer/written. No partial
 * write on errors. NULL/0 sizes; written excludes NUL. Thread-safe. */
static inline radix_status radix_format_u128(sl_u128 x,unsigned base,
                                              char *buf,size_t cap,size_t *written)
{return radix_wide_format_(x,0,base,buf,cap,written);}
static inline radix_status radix_format_i128(sl_i128 x,unsigned base,
                                              char *buf,size_t cap,size_t *written)
{
    sl_u128 m;int neg=(int)(x.hi>>63);m.lo=x.lo;m.hi=x.hi;
    if(neg)m=radix_wide_neg_(m);
    return radix_wide_format_(m,neg,base,buf,cap,written);
}
#endif
