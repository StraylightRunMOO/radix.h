#include "radix.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 8192u
#define REPS 128u
typedef struct sample { char str[RADIX_FORMAT_CAP]; size_t len; double value; } sample;
static sample data[N];
typedef struct complex_sample {
    char str[RADIX_COMPLEX_FORMAT_CAP];
    size_t len;
    mb_complex64 value;
} complex_sample;
static complex_sample complex_data[N];
static uint64_t state = UINT64_C(23489578341);

static uint64_t rng(void) {
    state ^= state >> 12; state ^= state << 25; state ^= state >> 27;
    return state * UINT64_C(2685821657736338717);
}
static double elapsed(clock_t start) { return (double)(clock()-start)/(double)CLOCKS_PER_SEC; }
static void report(const char *name, double t, size_t bytes) {
    const double count=(double)N*REPS;
    printf("%-24s %9.2f ns/token %9.2f Mtoken/s %9.2f MB/s\n",
           name,t*1e9/count,count/(t*1e6),(double)bytes*REPS/(t*1e6));
}

int main(void) {
    size_t i,j,bytes=0,chars=0,complex_bytes=0,complex_chars=0;
    double sum=0.,checksum=0.,t;
    clock_t start;
    const unsigned count=N;
    char buf[RADIX_COMPLEX_FORMAT_CAP];
    uint64_t b;
    for(i=0;i<count;++i) {
        /* Decimal inputs with 6 places and moderate magnitudes; same dataset
         * for all parsing comparisons. Value generated outside timing. */
        b=rng();
        data[i].len=(size_t)snprintf(data[i].str,sizeof(data[i].str),
            "%s%" PRIu64 ".%06" PRIu64 "e%d",
            b&1u?"-":"",b%1000000u,(b>>20)%1000000u,(int)(b%19u)-9);
        data[i].value=strtod(data[i].str,NULL);
        bytes+=data[i].len;
    }
    for(i=0;i<count;++i) {
        size_t k=(i+1u)%count;
        mb_complex64 parsed;
        int n=snprintf(complex_data[i].str,sizeof(complex_data[i].str),"%s%s%si",
                       data[i].str,data[k].str[0]=='-'?"":"+",data[k].str);
        if(n<0 || (size_t)n>=sizeof(complex_data[i].str)) return 1;
        complex_data[i].len=(size_t)n;
        complex_data[i].value.re=data[i].value;
        complex_data[i].value.im=data[k].value;
        complex_bytes+=complex_data[i].len;
        if(radix_parse_c64(complex_data[i].str,complex_data[i].len,&parsed)!=RADIX_OK ||
           parsed.re!=data[i].value || parsed.im!=data[k].value) return 1;
    }
    printf("Radix %s, %u tokens x %u repeats; CPU time, single thread\n",
           RADIX_VERSION,N,REPS);
    start=clock();
    for(j=0;j<REPS;++j) for(i=0;i<count;++i) {
        radix_decimal d;
        if(radix_scan_full(data[i].str,data[i].len,&d)!=RADIX_OK) return 1;
        sum+=(double)d.significand;
    }
    t=elapsed(start); report("scan/decompose",t,bytes);
    checksum+=sum; sum=0.;
    start=clock();
    for(j=0;j<REPS;++j) for(i=0;i<count;++i) {
        double d;
        if(radix_parse_f64(data[i].str,data[i].len,&d)!=RADIX_OK) return 1;
        sum+=d;
    }
    t=elapsed(start); report("radix_parse_f64",t,bytes);
    checksum+=sum; sum=0.;
    start=clock();
    for(j=0;j<REPS;++j) for(i=0;i<count;++i) sum+=strtod(data[i].str,NULL);
    t=elapsed(start); report("libc strtod",t,bytes);
    checksum+=sum;
    start=clock();
    for(j=0;j<REPS;++j) for(i=0;i<count;++i) {
        size_t n;
        if(radix_format_f64(data[i].value,buf,sizeof(buf),&n)!=RADIX_OK) return 1;
        chars+=n; checksum+=(unsigned char)buf[0];
    }
    t=elapsed(start); report("radix_format_f64",t,chars/REPS);
    sum=0.;
    start=clock();
    for(j=0;j<REPS;++j) for(i=0;i<count;++i) {
        mb_complex64 z;
        if(radix_parse_c64(complex_data[i].str,complex_data[i].len,&z)!=RADIX_OK) return 1;
        sum+=z.re+z.im;
    }
    t=elapsed(start); report("radix_parse_c64 (pair)",t,complex_bytes);
    checksum+=sum;
    start=clock();
    for(j=0;j<REPS;++j) for(i=0;i<count;++i) {
        size_t n;
        if(radix_format_c64(complex_data[i].value,buf,sizeof(buf),&n)!=RADIX_OK) return 1;
        complex_chars+=n; checksum+=(unsigned char)buf[0];
    }
    t=elapsed(start); report("radix_format_c64 (pair)",t,complex_chars/REPS);
    printf("checksum=%.17g; scalar/complex formatted bytes=%zu/%zu\n",checksum,chars,complex_chars);
    return 0;
}
