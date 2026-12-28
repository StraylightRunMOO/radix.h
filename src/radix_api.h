/* radix.h - bounded decimal conversion, MIT license.
 * Copyright (c) 2026 StraylightRunMOO
 * Define RADIX_IMPLEMENTATION in exactly one translation unit.
 */
#ifndef RADIX_H_INCLUDED
#define RADIX_H_INCLUDED

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* RADIX_EMBED_NUMBER_ABI */

#ifdef __cplusplus
extern "C" {
#endif

#define RADIX_VERSION "0.2.0"
#define RADIX_MAX_TOKEN 4096u
#define RADIX_FORMAT_CAP 32u
#define RADIX_MAX_COMPLEX_TOKEN (2u * RADIX_MAX_TOKEN + 16u)
#define RADIX_COMPLEX_FORMAT_CAP (2u * RADIX_FORMAT_CAP + 2u)

typedef enum radix_status {
    RADIX_OK = 0,
    RADIX_INVALID,       /* invalid argument or numeric syntax */
    RADIX_TRAILING,      /* valid prefix but extra bytes */
    RADIX_LIMIT,         /* token/representation exceeds supported limits */
    RADIX_OVERFLOW,      /* out of numeric range */
    RADIX_UNDERFLOW,     /* nonzero rounded to zero */
    RADIX_BUFFER,        /* insufficient output capacity */
    RADIX_NONFINITE,     /* formatting NaN or infinity */
    RADIX_BACKEND       /* backend rejected a scanner-validated token */
} radix_status;

/* A borrowed, scanned decimal token. Except for zero, its value is
 * (-1)^negative * significand * 10^exponent10 when fits_u64 and
 * exponent_exact are true. Leading/trailing significand zeros are removed.
 * If either flag is false, recover the exact digits/exponent from text.
 * text remains valid only while the underlying input is alive/unchanged.
 * Treat this descriptor as immutable; construct it only via radix_scan.
 */
typedef struct radix_decimal {
    const char *text;
    size_t length;
    size_t significant_digits;
    uint64_t significand; /* zero when !fits_u64 */
    int32_t exponent10;   /* bounded/saturated when !exponent_exact */
    bool negative;
    bool zero;
    bool fits_u64;
    bool exponent_exact;
} radix_decimal;

/* Shared Numberwang storage types. These are typedef aliases, not distinct
 * structs. Ratio producers initialize its reserved bytes to zero. */
typedef sl_ratio64 radix_ratio;
typedef sl_complex32 radix_complex32;
typedef sl_complex64 radix_complex64;

/* Exact complex component, separated sign and unsigned decimal magnitude.
 * Real/imaginary coefficients can borrow the input, or static "0"/"1" spans
 * for implicit zero/one. Magnitude is always a valid unsigned descriptor.
 * Consumers can use radix_decimal_ratio and then apply negative separately.
 * Construct only via radix_scan_complex_full; do not alter the descriptors. */
typedef struct radix_complex_component {
    radix_decimal magnitude;
    bool negative;
} radix_complex_component;

typedef struct radix_complex_decimal {
    radix_complex_component re, im;
} radix_complex_decimal;

/* All calls are allocation-free and reentrant; no global mutable state.
 * Inputs are bounded byte spans, not necessarily NUL-terminated.
 * Non-NULL output pointers must designate properly aligned objects, disjoint
 * from input and one another. Outputs unchanged on error unless stated.
 * Scalar grammar has no whitespace, grouping, locale, underscores,
 * hexadecimal floats, Inf/NaN. Complex grammar permits horizontal spaces.
 */

/* Scan one decimal prefix: [+-]?(digits[.digits?]?|.digits)([eE][+-]?digits)?
 * Exponent markers commit to the exponent grammar; "1e" is INVALID.
 * A successfully scanned token can be shorter than len. Tokens >4096
 * bytes return LIMIT, independent of any following delimiter. */
radix_status radix_scan(const char *text, size_t len, radix_decimal *out);

/* Like scan, but require the entire span to be one token. */
radix_status radix_scan_full(const char *text, size_t len, radix_decimal *out);

/* Convert scanner-produced descriptor to binary32/binary64 with nearest-even
 * rounding (IEEE-754 representation, normal floating-point environment).
 * Range errors write signed infinity / signed zero respectively.
 * Representable subnormals return OK. */
radix_status radix_decimal_f32(const radix_decimal *d, float *out);
radix_status radix_decimal_f64(const radix_decimal *d, double *out);

/* Full-span parse + conversion; same output/range semantics. */
radix_status radix_parse_f32(const char *text, size_t len, float *out);
radix_status radix_parse_f64(const char *text, size_t len, double *out);

/* Exact reduced ratio when normalized significand and reduced result fit
 * uint64_t. LIMIT if descriptor cannot be represented by this method.
 * No silent fallback to double. */
radix_status radix_decimal_ratio(const radix_decimal *d, radix_ratio *out);

/* Convert via exact ratio to signed fixed point (raw * 2^-fraction_bits).
 * Supports 0..63 fractional bits, nearest-even, no intermediate FP.
 * Inherits ratio's LIMIT; OVERFLOW leaves out untouched. */
radix_status radix_decimal_q64(const radix_decimal *d, unsigned fraction_bits,
                               sl_q64 *out);

/* Full-span integers in explicit radix 2..36, ASCII case insensitive digits.
 * Optional '+'; '-' accepted only for i64. No implicit base/prefix.
 * OVERFLOW or INVALID leaves output untouched. */
radix_status radix_parse_u64(const char *text, size_t len, unsigned base,
                             uint64_t *out);
radix_status radix_parse_i64(const char *text, size_t len, unsigned base,
                             int64_t *out);

/* Shortest round-trip significand, canonical scientific notation (Ryu).
 * Finite values only, signed zero preserved. Buffer is NUL terminated.
 * written (optional) is length excluding NUL on OK or BUFFER. No partial
 * writes: NULL buffer with zero capacity is a sizing query returning BUFFER.
 * RADIX_FORMAT_CAP bytes always suffice. */
radix_status radix_format_f32(float value, char *buffer, size_t capacity,
                              size_t *written);
radix_status radix_format_f64(double value, char *buffer, size_t capacity,
                              size_t *written);

/* Complex codec, full-span only. Real-first forms: real, [sign]i/j,
 * [sign]decimal i/j (no space before suffix), real +/- [decimal]i/j.
 * ASCII space/tab allowed around the whole token and around signs, but not
 * within a decimal or between its coefficient and suffix. No expression
 * evaluator; no imaginary-first sum, multiplication, NaN, or Inf. Missing
 * components default to +0; implicit imaginary magnitude is 1.
 * The global complex span limit is RADIX_MAX_COMPLEX_TOKEN; each decimal is
 * separately limited to RADIX_MAX_TOKEN. Output unchanged on syntax errors. */
radix_status radix_scan_complex_full(const char *text, size_t len,
                                      radix_complex_decimal *out);

/* Convert both components directly to requested width; nearest-even.
 * On range errors the complete pair is written with signed zeros/infinities;
 * OVERFLOW takes precedence over UNDERFLOW. Other failures leave it untouched. */
radix_status radix_complex_decimal_c32(const radix_complex_decimal *d,
                                        radix_complex32 *out);
radix_status radix_complex_decimal_c64(const radix_complex_decimal *d,
                                        radix_complex64 *out);
radix_status radix_parse_c32(const char *text, size_t len, radix_complex32 *out);
radix_status radix_parse_c64(const char *text, size_t len, radix_complex64 *out);

/* Finite-only canonical form, both components always explicit:
 * re[+-]abs(im)i, each with Ryu shortest scientific digits. Preserves both
 * signed zero bits. No partial writes, same capacity/written rules as scalar
 * formatting. RADIX_COMPLEX_FORMAT_CAP bytes always suffice. */
radix_status radix_format_c32(radix_complex32 value, char *buffer,
                              size_t capacity, size_t *written);
radix_status radix_format_c64(radix_complex64 value, char *buffer,
                              size_t capacity, size_t *written);

/* Immutable status name, safe for unknown enum values. */
const char *radix_status_string(radix_status status);

#ifdef __cplusplus
}
#endif
#endif /* RADIX_H_INCLUDED */

#if defined(RADIX_IMPLEMENTATION) && !defined(RADIX_IMPLEMENTATION_INCLUDED)
#define RADIX_IMPLEMENTATION_INCLUDED

#include <float.h>
#include <limits.h>
#include <string.h>
#include <math.h>
#if CHAR_BIT != 8 || FLT_RADIX != 2 || FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128 || \
    DBL_MANT_DIG != 53 || DBL_MAX_EXP != 1024
#error "Radix requires IEEE binary32/binary64 and 8-bit bytes"
#endif
#if defined(__FAST_MATH__)
#error "Radix requires IEEE floating-point semantics; disable fast-math"
#endif
typedef char radix_require_binary32[sizeof(float) == 4 ? 1 : -1];
typedef char radix_require_binary64[sizeof(double) == 8 ? 1 : -1];
