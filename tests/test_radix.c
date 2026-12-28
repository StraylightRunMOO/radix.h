#include "radix.h"
#include "radix_units.h"
#include "../third_party/numberwang/number_abi.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <locale.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)
#define SCAN(s, d) radix_scan_full((s), sizeof(s)-1u, (d))
#define F64(s, x) radix_parse_f64((s), sizeof(s)-1u, (x))
#define F32(s, x) radix_parse_f32((s), sizeof(s)-1u, (x))
#define U64(s,b,x) radix_parse_u64((s),sizeof(s)-1u,(b),(x))
#define I64(s,b,x) radix_parse_i64((s),sizeof(s)-1u,(b),(x))

static uint64_t state = UINT64_C(0x4acbdf9455ed);
static uint64_t rng(void) {
    state ^= state >> 12; state ^= state << 25; state ^= state >> 27;
    return state * UINT64_C(2685821657736338717);
}
static uint64_t bits64(double d) { uint64_t b; memcpy(&b,&d,8); return b; }
static uint32_t bits32(float d) { uint32_t b; memcpy(&b,&d,4); return b; }

static void scan_and_fixed(void) {
    radix_decimal d;
    radix_ratio r;
    int64_t i;
    uint64_t u;
    const char span[] = {'+','1','2','.','5','0','0','e','-','1','k','g'};
    char large[RADIX_MAX_TOKEN+1u];
    CHECK(radix_scan_unit_prefix("3eV",3,&d)==RADIX_OK && d.length==1);
    CHECK(radix_scan_unit_prefix("3E-2m",5,&d)==RADIX_OK && d.length==4 && d.exponent10==-2);
    CHECK(radix_scan_unit_prefix("1e+",3,&d)==RADIX_OK && d.length==1);
    CHECK(radix_scan("1e+",3,&d)==RADIX_INVALID);
    CHECK(radix_scan_unit_prefix(".eV",3,&d)==RADIX_INVALID);
    CHECK(radix_scan(span,sizeof(span),&d)==RADIX_OK);
    CHECK(d.length==10 && d.significand==125 && d.exponent10==-2 &&
          d.fits_u64 && d.exponent_exact && d.significant_digits==3);
    CHECK(radix_decimal_ratio(&d,&r)==RADIX_OK && r.numerator==5 && r.denominator==4);
    CHECK(memcmp(r.reserved,"\0\0\0\0\0\0\0",7)==0);
    CHECK(radix_decimal_q64(&d,16,&i)==RADIX_OK && i==81920);
    CHECK(radix_scan_full(span,sizeof(span),&d)==RADIX_TRAILING && d.length==10);
    CHECK(SCAN("-000.000e999999999999",&d)==RADIX_OK && d.zero && d.negative);
    CHECK(radix_decimal_ratio(&d,&r)==RADIX_OK && r.numerator==0 && r.denominator==1 && r.negative);
    CHECK(SCAN("1844674407370955161500",&d)==RADIX_OK && d.fits_u64 && d.significand==UINT64_MAX && d.exponent10==2);
    CHECK(radix_decimal_ratio(&d,&r)==RADIX_LIMIT);
    CHECK(SCAN("18446744073709551616",&d)==RADIX_OK && !d.fits_u64 && d.significand==0);
    CHECK(SCAN("1e99999999",&d)==RADIX_OK && !d.exponent_exact);
    CHECK(SCAN("0.000000000000000000125",&d)==RADIX_OK);
    CHECK(radix_decimal_ratio(&d,&r)==RADIX_OK && r.numerator==1 && r.denominator==UINT64_C(8000000000000000000));
    CHECK(SCAN(".5",&d)==RADIX_OK && radix_decimal_q64(&d,0,&i)==RADIX_OK && i==0);
    CHECK(SCAN("1.5",&d)==RADIX_OK && radix_decimal_q64(&d,0,&i)==RADIX_OK && i==2);
    CHECK(SCAN("-2.5",&d)==RADIX_OK && radix_decimal_q64(&d,0,&i)==RADIX_OK && i==-2);
    CHECK(SCAN("-1",&d)==RADIX_OK && radix_decimal_q64(&d,63,&i)==RADIX_OK && i==INT64_MIN);
    CHECK(SCAN("1",&d)==RADIX_OK && radix_decimal_q64(&d,63,&i)==RADIX_OVERFLOW && i==INT64_MIN);
    CHECK(SCAN("1.",&d)==RADIX_OK);
    CHECK(SCAN("1e+",&d)==RADIX_INVALID);
    CHECK(SCAN("+.",&d)==RADIX_INVALID);
    CHECK(SCAN(" 1",&d)==RADIX_INVALID);
    CHECK(SCAN("1,5",&d)==RADIX_TRAILING);
    CHECK(SCAN("0x1",&d)==RADIX_TRAILING);
    CHECK(SCAN("nan",&d)==RADIX_INVALID);
    CHECK(SCAN("1\0",&d)==RADIX_TRAILING);
    memset(large,'1',sizeof(large));
    CHECK(radix_scan(large,sizeof(large),&d)==RADIX_LIMIT);
    CHECK(radix_scan(large,RADIX_MAX_TOKEN,&d)==RADIX_OK);
    CHECK(U64("FFFFFFFFFFFFFFFF",16,&u)==RADIX_OK && u==UINT64_MAX);
    CHECK(U64("18446744073709551616",10,&u)==RADIX_OVERFLOW && u==UINT64_MAX);
    CHECK(U64("-0",10,&u)==RADIX_INVALID);
    CHECK(U64("z",36,&u)==RADIX_OK && u==35);
    CHECK(I64("-9223372036854775808",10,&i)==RADIX_OK && i==INT64_MIN);
    CHECK(I64("9223372036854775808",10,&i)==RADIX_OVERFLOW && i==INT64_MIN);
    CHECK(I64("+101",2,&i)==RADIX_OK && i==5);
    CHECK(I64("0x12",16,&i)==RADIX_INVALID);
}

static void edge(void) {
    double d=123.;
    float f=123.f;
    char s[RADIX_FORMAT_CAP] = "untouched";
    size_t n=0;
    const char raw[] = {'1','.','2','3'};
    CHECK(radix_parse_f64(raw,sizeof(raw),&d)==RADIX_OK && d==1.23);
    CHECK(F64("-0.00e99999",&d)==RADIX_OK && bits64(d)==UINT64_C(0x8000000000000000));
    CHECK(F32("-0.00e99999",&f)==RADIX_OK && bits32(f)==UINT32_C(0x80000000));
    CHECK(F64("1.7976931348623157e308",&d)==RADIX_OK && d==DBL_MAX);
    CHECK(F64("1.7976931348623159e308",&d)==RADIX_OVERFLOW && isinf(d));
    CHECK(F64("4.9406564584124654e-324",&d)==RADIX_OK && bits64(d)==1);
    CHECK(F64("-2e-324",&d)==RADIX_UNDERFLOW && bits64(d)==UINT64_C(0x8000000000000000));
    CHECK(F32("1.401298464324817e-45",&f)==RADIX_OK && bits32(f)==1);
    CHECK(F32("7e-46",&f)==RADIX_UNDERFLOW && bits32(f)==0);
    CHECK(F32("3.4028234663852886e38",&f)==RADIX_OK && f==FLT_MAX);
    CHECK(F32("-3.4028235677973367e38",&f)==RADIX_OVERFLOW && isinf(f) && signbit(f));
    CHECK(F64("1.00000000000000011102230246251565404236316680908203125",&d)==RADIX_OK && d==1.);
    CHECK(F64("1.000000000000000111022302462515654042363166809082031250001",&d)==RADIX_OK && bits64(d)==bits64(1.)+1u);
    /* A number just above an exact binary32 midpoint would double-round
     * incorrectly if parsed through a binary64 first. */
    CHECK(F32("1.000000059604644775390625",&f)==RADIX_OK && f==1.f);
    CHECK(F32("1.00000005960464477539062500000001",&f)==RADIX_OK && bits32(f)==bits32(1.f)+1u);
    CHECK(F64("-1e999999999999999",&d)==RADIX_OVERFLOW && isinf(d) && signbit(d));
    CHECK(F64("-1e-999999999999999",&d)==RADIX_UNDERFLOW && signbit(d));
    CHECK(F64("1e+000000000000000000000000000002",&d)==RADIX_OK && d==100.);
    CHECK(F64("1e",&d)==RADIX_INVALID && d==100.);
    CHECK(radix_format_f64(1.5,s,1,&n)==RADIX_BUFFER && n==5 && strcmp(s,"untouched")==0);
    CHECK(radix_format_f64(1.5,NULL,0,&n)==RADIX_BUFFER && n==5);
    CHECK(radix_format_f64(INFINITY,s,sizeof(s),&n)==RADIX_NONFINITE && strcmp(s,"untouched")==0);
    CHECK(radix_format_f64(-0.0,s,sizeof(s),&n)==RADIX_OK && strcmp(s,"-0E0")==0);
    CHECK(radix_parse_f64(s,n,&d)==RADIX_OK && signbit(d));
}

static void compare_libc(const char *s, size_t n) {
    char *end;
    double d, ref;
    float f, fre;
    radix_status st;
    ref=strtod(s,&end);
    CHECK(end==s+n);
    st=radix_parse_f64(s,n,&d);
    if (!((st==RADIX_OK || st==RADIX_OVERFLOW || st==RADIX_UNDERFLOW) && bits64(d)==bits64(ref))) {
        fprintf(stderr,"double mismatch: %.120s len=%zu status=%s got=%a ref=%a\n",s,n,radix_status_string(st),d,ref);
        exit(1);
    }
    fre=strtof(s,&end);
    CHECK(end==s+n);
    st=radix_parse_f32(s,n,&f);
    if (!((st==RADIX_OK || st==RADIX_OVERFLOW || st==RADIX_UNDERFLOW) && bits32(f)==bits32(fre))) {
        fprintf(stderr,"float mismatch: %.120s len=%zu status=%s got=%a ref=%a\n",s,n,radix_status_string(st),(double)f,(double)fre);
        exit(1);
    }
}

static void random_checks(void) {
    unsigned i;
    char s[RADIX_MAX_TOKEN+1u];
    CHECK(setlocale(LC_NUMERIC,"C")!=NULL);
    for (i=0;i<150000u;++i) {
        uint64_t b=rng();
        uint32_t a=(uint32_t)rng();
        double d,x;
        float f,y;
        size_t n;
        memcpy(&d,&b,8);
        memcpy(&f,&a,4);
        if (isfinite(d)) {
            CHECK(radix_format_f64(d,s,sizeof(s),&n)==RADIX_OK);
            CHECK(radix_parse_f64(s,n,&x)==RADIX_OK && bits64(x)==b);
            compare_libc(s,n);
        }
        if (isfinite(f)) {
            CHECK(radix_format_f32(f,s,sizeof(s),&n)==RADIX_OK);
            CHECK(radix_parse_f32(s,n,&y)==RADIX_OK && bits32(y)==a);
        }
    }
    for (i=0;i<20000u;++i) {
        size_t j=0,k,n = i<1000u ? 1u+(size_t)(rng()%4000u) : 1u+(size_t)(rng()%80u);
        int e=(int)(rng()%801u)-400-(int)n;
        if (rng()&1u) s[j++]='-';
        s[j++]=(char)('1'+rng()%9u);
        for(k=1;k<n;++k) s[j++]=(char)('0'+rng()%10u);
        j+=(size_t)snprintf(s+j,sizeof(s)-j,"e%d",e);
        compare_libc(s,j);
    }
    /* Exponent after thousands of leading zeros; bounded non-NUL input. */
    memset(s,'0',4000);
    memcpy(s+4000,"1e-2",5);
    compare_libc(s,4004);
}

static void locale_check(void) {
    const char *loc = setlocale(LC_NUMERIC,"de_DE.UTF-8");
    double d;
    char s[RADIX_FORMAT_CAP];
    if (!loc) loc = setlocale(LC_NUMERIC,"de_DE.utf8");
    if (loc) {
        CHECK(F64("2.54",&d)==RADIX_OK && d==2.54);
        CHECK(F64("2,54",&d)==RADIX_TRAILING);
        CHECK(radix_format_f64(d,s,sizeof(s),NULL)==RADIX_OK && strcmp(s,"2.54E0")==0);
        {
            sl_complex64 z;
            CHECK(radix_parse_c64("2.54-1.5i",9,&z)==RADIX_OK && z.re==2.54 && z.im==-1.5);
        }
        puts("radix: decimal-comma locale independence passed");
    } else puts("radix: decimal-comma locale not installed (skip)");
    CHECK(setlocale(LC_NUMERIC,"C")!=NULL);
}

static void malformed_spans(void) {
    unsigned i;
    for(i=0;i<30000u;++i) {
        /* Exact allocation size: ASan detects reads past the span boundary. */
        size_t j, n=(size_t)(rng()%96u)+1u;
        char *s=malloc(n);
        radix_decimal d;
        double v;
        float f;
        radix_status st;
        CHECK(s!=NULL);
        for(j=0;j<n;++j) {
            const char alphabet[]="0123456789.+-eE,_xyzij \t";
            s[j]=(rng()&3u) ? alphabet[rng()%(sizeof(alphabet)-1u)] : (char)(unsigned char)rng();
        }
        st=radix_scan(s,n,&d);
        if(st==RADIX_OK) {
            CHECK(d.length<=n && d.length>0);
            st=radix_decimal_f64(&d,&v);
            CHECK(st==RADIX_OK || st==RADIX_OVERFLOW || st==RADIX_UNDERFLOW);
            st=radix_decimal_f32(&d,&f);
            CHECK(st==RADIX_OK || st==RADIX_OVERFLOW || st==RADIX_UNDERFLOW);
        }
        {
            sl_complex64 z;
            sl_complex32 w;
            radix_complex_decimal cd;
            st=radix_scan_complex_full(s,n,&cd);
            if(st==RADIX_OK) {
                st=radix_complex_decimal_c64(&cd,&z);
                CHECK(st==RADIX_OK || st==RADIX_OVERFLOW || st==RADIX_UNDERFLOW);
                st=radix_complex_decimal_c32(&cd,&w);
                CHECK(st==RADIX_OK || st==RADIX_OVERFLOW || st==RADIX_UNDERFLOW);
            }
        }
        free(s);
    }
}

#define C64(s, z) radix_parse_c64((s), sizeof(s)-1u, (z))
#define C32(s, z) radix_parse_c32((s), sizeof(s)-1u, (z))
#define CSCAN(s, d) radix_scan_complex_full((s), sizeof(s)-1u, (d))

static void complex_edges(void) {
    sl_complex64 z = {123.,456.};
    sl_complex32 w = {123.f,456.f};
    radix_complex_decimal d;
    sl_ratio64 exact;
    char buf[RADIX_COMPLEX_FORMAT_CAP] = "untouched";
    char large[RADIX_MAX_COMPLEX_TOKEN+1u];
    size_t n = 0;
    const char raw[] = {'3',' ','-',' ','2','i'};
    CHECK(C64("i",&z)==RADIX_OK && z.re==0. && z.im==1.);
    CHECK(C64("-i",&z)==RADIX_OK && z.re==0. && z.im==-1.);
    CHECK(C64("+j",&z)==RADIX_OK && z.re==0. && z.im==1.);
    CHECK(C64("3i",&z)==RADIX_OK && z.re==0. && z.im==3.);
    CHECK(C64("3 + 2i",&z)==RADIX_OK && z.re==3. && z.im==2.);
    CHECK(radix_parse_c64(raw,sizeof(raw),&z)==RADIX_OK && z.re==3. && z.im==-2.);
    CHECK(C64(" \t-3.5e+1 - i\t ",&z)==RADIX_OK && z.re==-35. && z.im==-1.);
    CHECK(C64("2.5e-3 - 7e2j",&z)==RADIX_OK && z.re==0.0025 && z.im==-700.);
    CHECK(C64("3.14",&z)==RADIX_OK && z.re==3.14 && bits64(z.im)==0);
    CHECK(C64("-0-0i",&z)==RADIX_OK && signbit(z.re) && signbit(z.im));
    CHECK(C64("-0i",&z)==RADIX_OK && bits64(z.re)==0 && signbit(z.im));
    CHECK(C32("-0+0i",&w)==RADIX_OK && signbit(w.re) && !signbit(w.im));
    CHECK(CSCAN("2.54 - 0.125i",&d)==RADIX_OK &&
          d.re.magnitude.significand==254 && d.re.magnitude.exponent10==-2 &&
          d.im.magnitude.significand==125 && d.im.magnitude.exponent10==-3 &&
          !d.im.magnitude.negative && d.im.negative);
    CHECK(radix_decimal_ratio(&d.im.magnitude,&exact)==RADIX_OK &&
          exact.numerator==1 && exact.denominator==8 && !exact.negative);
    CHECK(radix_complex_decimal_c64(&d,&z)==RADIX_OK && z.re==2.54 && z.im==-0.125);
    CHECK(CSCAN("i",&d)==RADIX_OK && d.re.magnitude.zero && d.im.magnitude.significand==1);
    CHECK(C64("1e-999-1e999i",&z)==RADIX_OVERFLOW && bits64(z.re)==0 &&
          isinf(z.im) && signbit(z.im));
    CHECK(C64("-1e-999+2i",&z)==RADIX_UNDERFLOW && signbit(z.re) && z.im==2.);
    CHECK(C64("3-4i",&z)==RADIX_OK);
    CHECK(C64("3 + ",&z)==RADIX_INVALID && z.re==3. && z.im==-4.);
    CHECK(C64("3+2",&z)==RADIX_INVALID);
    CHECK(C64("1e+i",&z)==RADIX_INVALID);
    CHECK(C64("3 + -2i",&z)==RADIX_INVALID);
    CHECK(C64("3+2 i",&z)==RADIX_INVALID);
    CHECK(C64("3-2i+1",&z)==RADIX_TRAILING);
    CHECK(C64("2i+3",&z)==RADIX_TRAILING);
    CHECK(C64("3+2ii",&z)==RADIX_TRAILING);
    CHECK(C64("3+2I",&z)==RADIX_INVALID);
    CHECK(C64("3+2*i",&z)==RADIX_INVALID);
    CHECK(C64("3+NaNi",&z)==RADIX_INVALID);
    CHECK(C64("  ",&z)==RADIX_INVALID);
    CHECK(C64("3+2i\0",&z)==RADIX_TRAILING);
    CHECK(radix_parse_c64(NULL,5,&z)==RADIX_INVALID);
    CHECK(radix_parse_c64("i",1,NULL)==RADIX_INVALID);
    CHECK(radix_scan_complex_full("i",1,NULL)==RADIX_INVALID);
    CHECK(radix_complex_decimal_c64(NULL,&z)==RADIX_INVALID);
    CHECK(z.re==3. && z.im==-4.);
    memset(large,'1',sizeof(large));
    CHECK(radix_scan_complex_full(large,sizeof(large),&d)==RADIX_LIMIT);
    CHECK(radix_scan_complex_full(large,RADIX_MAX_TOKEN+1u,&d)==RADIX_LIMIT);
    /* Each max-size magnitude fits independently in the complex span. */
    memset(large,'0',sizeof(large));
    large[RADIX_MAX_TOKEN-1u]='1';
    large[RADIX_MAX_TOKEN]='+';
    large[2u*RADIX_MAX_TOKEN]='1';
    large[2u*RADIX_MAX_TOKEN+1u]='i';
    CHECK(radix_parse_c64(large,2u*RADIX_MAX_TOKEN+2u,&z)==RADIX_OK && z.re==1. && z.im==1.);
    /* Just above a binary32 midpoint, for both signs and components. */
    CHECK(C32("1.00000005960464477539062500000001-1.00000005960464477539062500000001i",&w)==RADIX_OK &&
          bits32(w.re)==UINT32_C(0x3f800001) && bits32(w.im)==UINT32_C(0xbf800001));
    CHECK(C64("-0-0i",&z)==RADIX_OK);
    CHECK(radix_format_c64(z,buf,1,&n)==RADIX_BUFFER && n==9 && strcmp(buf,"untouched")==0);
    CHECK(radix_format_c64(z,NULL,0,&n)==RADIX_BUFFER && n==9);
    CHECK(radix_format_c64(z,buf,sizeof(buf),&n)==RADIX_OK && strcmp(buf,"-0E0-0E0i")==0);
    CHECK(radix_parse_c64(buf,n,&z)==RADIX_OK && signbit(z.re) && signbit(z.im));
    z.im=INFINITY;
    CHECK(radix_format_c64(z,buf,sizeof(buf),&n)==RADIX_NONFINITE && strcmp(buf,"-0E0-0E0i")==0);
    CHECK(C64("3+2i",&z)==RADIX_OK);
    CHECK(radix_format_c64(z,buf,sizeof(buf),&n)==RADIX_OK && strcmp(buf,"3E0+2E0i")==0);
    CHECK(radix_format_c64(z,NULL,1,&n)==RADIX_INVALID);
    CHECK(C32("-0-0i",&w)==RADIX_OK && radix_format_c32(w,buf,sizeof(buf),&n)==RADIX_OK &&
          strcmp(buf,"-0E0-0E0i")==0 && radix_parse_c32(buf,n,&w)==RADIX_OK &&
          signbit(w.re) && signbit(w.im));
}

static void complex_roundtrips(void) {
    unsigned i;
    char buf[RADIX_COMPLEX_FORMAT_CAP];
    for (i=0;i<100000u;++i) {
        uint64_t a=rng(),b=rng();
        uint32_t c=(uint32_t)rng(),d=(uint32_t)rng();
        sl_complex64 z,w;
        sl_complex32 x,y;
        size_t n;
        memcpy(&z.re,&a,8); memcpy(&z.im,&b,8);
        memcpy(&x.re,&c,4); memcpy(&x.im,&d,4);
        if (isfinite(z.re) && isfinite(z.im)) {
            CHECK(radix_format_c64(z,buf,sizeof(buf),&n)==RADIX_OK);
            CHECK(n==strlen(buf) && n<RADIX_COMPLEX_FORMAT_CAP);
            CHECK(radix_parse_c64(buf,n,&w)==RADIX_OK);
            CHECK(bits64(w.re)==a && bits64(w.im)==b);
        }
        if (isfinite(x.re) && isfinite(x.im)) {
            CHECK(radix_format_c32(x,buf,sizeof(buf),&n)==RADIX_OK);
            CHECK(radix_parse_c32(buf,n,&y)==RADIX_OK);
            CHECK(bits32(y.re)==c && bits32(y.im)==d);
        }
    }
}

int main(void) {
    scan_and_fixed();
    edge();
    complex_edges();
    complex_roundtrips();
    random_checks();
    locale_check();
    malformed_spans();
    puts("radix: scanner, exact conversion, scalar/complex edge cases, 150k scalar and 100k complex round-trip iterations, and 20k decimal oracle cases passed");
    return 0;
}
