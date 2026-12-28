/* SPDX-License-Identifier: MIT. Optional bounded scalar batch codec. */
#ifndef RADIX_BATCH_H
#define RADIX_BATCH_H
#include "radix.h"
typedef struct radix_span {const char *text;size_t len;} radix_span;
/* Parse exactly count borrowed spans. Each status is written independently;
 * per-item outputs follow radix_parse_f64/f32 semantics (range writes signed
 * infinity/zero, syntax leaves unchanged). Outer return only validates batch
 * arguments. All arrays normally aligned, disjoint, length >= count; spans
 * remain valid and immutable. Count zero permits null arrays. Allocation-free
 * and thread-safe with independent output arrays. */
static inline radix_status radix_parse_f64_batch(const radix_span *spans,size_t count,
                                                 double *out,radix_status *status)
{
    size_t i;
    if(count&&(!spans||!out||!status))return RADIX_INVALID;
    if(count>SIZE_MAX/sizeof(*spans)||count>SIZE_MAX/sizeof(*out)||
       count>SIZE_MAX/sizeof(*status))return RADIX_LIMIT;
    for(i=0;i<count;i++)status[i]=radix_parse_f64(spans[i].text,spans[i].len,&out[i]);
    return RADIX_OK;
}
static inline radix_status radix_parse_f32_batch(const radix_span *spans,size_t count,
                                                 float *out,radix_status *status)
{
    size_t i;
    if(count&&(!spans||!out||!status))return RADIX_INVALID;
    if(count>SIZE_MAX/sizeof(*spans)||count>SIZE_MAX/sizeof(*out)||
       count>SIZE_MAX/sizeof(*status))return RADIX_LIMIT;
    for(i=0;i<count;i++)status[i]=radix_parse_f32(spans[i].text,spans[i].len,&out[i]);
    return RADIX_OK;
}
#endif
