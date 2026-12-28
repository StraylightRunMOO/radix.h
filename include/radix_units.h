/* Optional unit-language lexer profile; the strict radix_scan API is unchanged.
 * SPDX-License-Identifier: MIT
 */
#ifndef RADIX_UNITS_H_INCLUDED
#define RADIX_UNITS_H_INCLUDED
#include "radix.h"

/* Scan a numeric prefix with optional adjacent units (e.g. 3eV). If e/E
 * does not begin a complete exponent prefix (optional sign then digit),
 * leave it to the caller's grammar. A valid exponent commits to digits.
 * Inherits radix_scan's limits, borrowed span, output/error and thread
 * safety contracts. Does not validate any unit or accept whitespace.
 * This must NOT replace radix_scan_full for ordinary numeric fields. */
static inline radix_status radix_scan_unit_prefix(const char *text,size_t len,
                                                   radix_decimal *out)
{
    size_t i=0,j;
    int dot=0;
    if(!text || !out || !len) return RADIX_INVALID;
    if(text[i]=='+' || text[i]=='-') ++i;
    while(i<len &&
          ((text[i]>='0' && text[i]<='9') || (!dot && text[i]=='.'))) {
        if(text[i]=='.') dot=1;
        if(i==RADIX_MAX_TOKEN) return RADIX_LIMIT;
        ++i;
    }
    if(i<len && (text[i]=='e' || text[i]=='E')) {
        j=i+1;
        if(j<len && (text[j]=='+' || text[j]=='-')) ++j;
        if(j==len || text[j]<'0' || text[j]>'9')
            return radix_scan(text,i,out);
    }
    return radix_scan(text,len,out);
}
#endif
