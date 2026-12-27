/*
MIT License

Copyright (c) 2026 StraylightRunMOO

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
/*
 * mathbits number_abi.h — Straylight numeric storage ABI, revision 1.
 * Copyright (c) 2026 StraylightRunMOO.
 * SPDX-License-Identifier: MIT
 *
 * This header is the canonical definition in mathbits. Other single-header
 * libraries may embed a byte-for-byte copy, including the version check.
 * No implementation macro, allocator, math library, or compiler extensions.
 */
#ifndef MATHBITS_NUMBER_ABI_H
#define MATHBITS_NUMBER_ABI_H
#define MATHBITS_NUMBER_ABI_VERSION 1u

#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <float.h>

#if CHAR_BIT != 8 || FLT_RADIX != 2 || FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128 || FLT_MIN_EXP != -125 || \
    DBL_MANT_DIG != 53 || DBL_MAX_EXP != 1024 || DBL_MIN_EXP != -1021
#error "Mathbits number ABI requires 8-bit bytes, binary32 and binary64"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Native-endian, naturally aligned storage. Scalar aliases are not new
 * arithmetic types. F16/BF16 are raw encoded bits, not C arithmetic types.
 * bool8 is exactly 0 or 1, not an arbitrary C/C++ bool representation. */
typedef uint8_t mb_bool8;
typedef int8_t mb_i8;
typedef uint8_t mb_u8;
typedef int16_t mb_i16;
typedef uint16_t mb_u16;
typedef int32_t mb_i32;
typedef uint32_t mb_u32;
typedef int64_t mb_i64;
typedef uint64_t mb_u64;
typedef uint16_t mb_f16_bits;
typedef uint16_t mb_bf16_bits;
typedef float mb_f32;
typedef double mb_f64;

/* Explicit two-limb integers, least-significant limb first (by field,
 * independent of host byte order). Signed values are 128-bit two's
 * complement bit patterns, not a signed native compiler extension.
 * Arithmetic, overflow and promotion policy belong to the caller. */
typedef struct mb_u128 { uint64_t lo, hi; } mb_u128;
typedef struct mb_i128 { uint64_t lo, hi; } mb_i128;

/* Interleaved by value. Width in type name is per component, NOT total bits.
 * For array interop use matching typed storage or copy fields/memcpy;
 * do not cast an array of structs to an array of scalars or another struct
 * type and dereference it. Split arrays stay split at their API boundary. */
typedef struct mb_complex32 { mb_f32 re, im; } mb_complex32;
typedef struct mb_complex64 { mb_f64 re, im; } mb_complex64;

/* Exact reduced sign-magnitude ratio, denominator > 0, negative 0 or 1.
 * Zero has denominator 1, either sign is permitted. Reserved bytes MUST be
 * zero in producers; consumers ignore them in ABI v1. No ownership. */
typedef struct mb_ratio64 {
    uint64_t numerator, denominator;
    uint8_t negative;
    uint8_t reserved[7];
} mb_ratio64;

/* Fixed-point storage. For q64 the number of fractional bits (0..63)
 * must be supplied by the surrounding API/metadata, not per sample.
 * q16_16 and uq16_16 have an intrinsic 16-bit fractional scale. */
typedef int64_t mb_q64;
typedef int32_t mb_q16_16;
typedef uint32_t mb_uq16_16;

/* Stable explicit numeric dtype IDs. Not GGML/Safetensors/NumPy IDs,
 * not a VM NaN-box tag, not an on-disk serialization format.
 * Use mb_dtype, not an enum object, across C/FFI boundaries. */
typedef uint32_t mb_dtype;
enum {
    MB_DTYPE_INVALID = 0,
    MB_DTYPE_BOOL8 = 1,
    MB_DTYPE_I8 = 2,
    MB_DTYPE_U8 = 3,
    MB_DTYPE_I16 = 4,
    MB_DTYPE_U16 = 5,
    MB_DTYPE_I32 = 6,
    MB_DTYPE_U32 = 7,
    MB_DTYPE_I64 = 8,
    MB_DTYPE_U64 = 9,
    MB_DTYPE_I128 = 10,
    MB_DTYPE_U128 = 11,
    MB_DTYPE_F16 = 12,
    MB_DTYPE_BF16 = 13,
    MB_DTYPE_F32 = 14,
    MB_DTYPE_F64 = 15,
    MB_DTYPE_COMPLEX_F32 = 16,
    MB_DTYPE_COMPLEX_F64 = 17,
    MB_DTYPE_RATIO64 = 18,
    MB_DTYPE_Q64 = 19,
    MB_DTYPE_Q16_16 = 20,
    MB_DTYPE_UQ16_16 = 21
};

/* Element storage size in bytes; 0 for unknown/non-storage IDs.
 * No allocation, no side effects, reentrant, no pointers/aliasing contract.
 * This does not determine alignment, quantization block size, or Q metadata. */
static inline size_t mb_dtype_size(mb_dtype dtype) {
    switch (dtype) {
        case MB_DTYPE_BOOL8: case MB_DTYPE_I8: case MB_DTYPE_U8: return 1;
        case MB_DTYPE_I16: case MB_DTYPE_U16:
        case MB_DTYPE_F16: case MB_DTYPE_BF16: return 2;
        case MB_DTYPE_I32: case MB_DTYPE_U32: case MB_DTYPE_F32:
        case MB_DTYPE_Q16_16: case MB_DTYPE_UQ16_16: return 4;
        case MB_DTYPE_I64: case MB_DTYPE_U64: case MB_DTYPE_F64:
        case MB_DTYPE_COMPLEX_F32: case MB_DTYPE_Q64: return 8;
        case MB_DTYPE_I128: case MB_DTYPE_U128: case MB_DTYPE_COMPLEX_F64: return 16;
        case MB_DTYPE_RATIO64: return 24;
        default: return 0;
    }
}

/* C99-compatible compile-time layout checks (also valid in C11/C++).
 * Do not use pragma pack or force stronger alignment. Alignment is natural
 * for this target's ABI, not a fixed cross-architecture alignment promise. */
typedef char mb_abi_f32_size[(sizeof(mb_f32) == 4) ? 1 : -1];
typedef char mb_abi_f64_size[(sizeof(mb_f64) == 8) ? 1 : -1];
typedef char mb_abi_c32_layout[(sizeof(mb_complex32) == 8 &&
    offsetof(mb_complex32, re) == 0 && offsetof(mb_complex32, im) == 4) ? 1 : -1];
typedef char mb_abi_c64_layout[(sizeof(mb_complex64) == 16 &&
    offsetof(mb_complex64, re) == 0 && offsetof(mb_complex64, im) == 8) ? 1 : -1];
typedef char mb_abi_u128_layout[(sizeof(mb_u128) == 16 &&
    offsetof(mb_u128, lo) == 0 && offsetof(mb_u128, hi) == 8) ? 1 : -1];
typedef char mb_abi_i128_layout[(sizeof(mb_i128) == 16 &&
    offsetof(mb_i128, lo) == 0 && offsetof(mb_i128, hi) == 8) ? 1 : -1];
typedef char mb_abi_ratio_layout[(sizeof(mb_ratio64) == 24 &&
    offsetof(mb_ratio64, numerator) == 0 && offsetof(mb_ratio64, denominator) == 8 &&
    offsetof(mb_ratio64, negative) == 16 && offsetof(mb_ratio64, reserved) == 17) ? 1 : -1];
typedef char mb_abi_dtype_size[(sizeof(mb_dtype) == 4) ? 1 : -1];

/* On C11/C++11, additionally reject under-aligned or over-aligned versions
 * of these aggregates. C99 has no standard alignof operator. */
#if defined(__cplusplus) && __cplusplus >= 201103L
#define MB_ABI_ALIGNOF(t) alignof(t)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define MB_ABI_ALIGNOF(t) _Alignof(t)
#endif
#ifdef MB_ABI_ALIGNOF
typedef char mb_abi_c32_align[(MB_ABI_ALIGNOF(mb_complex32) == MB_ABI_ALIGNOF(mb_f32)) ? 1 : -1];
typedef char mb_abi_c64_align[(MB_ABI_ALIGNOF(mb_complex64) == MB_ABI_ALIGNOF(mb_f64)) ? 1 : -1];
typedef char mb_abi_u128_align[(MB_ABI_ALIGNOF(mb_u128) == MB_ABI_ALIGNOF(uint64_t)) ? 1 : -1];
typedef char mb_abi_i128_align[(MB_ABI_ALIGNOF(mb_i128) == MB_ABI_ALIGNOF(uint64_t)) ? 1 : -1];
typedef char mb_abi_ratio_align[(MB_ABI_ALIGNOF(mb_ratio64) == MB_ABI_ALIGNOF(uint64_t)) ? 1 : -1];
#undef MB_ABI_ALIGNOF
#endif

#ifdef __cplusplus
}
#endif
#endif /* MATHBITS_NUMBER_ABI_H */

/* Outside the include guard: fail loudly if an incompatible embedded
 * definition was already included. Compatible copies coexist in any order. */
#if !defined(MATHBITS_NUMBER_ABI_VERSION) || MATHBITS_NUMBER_ABI_VERSION != 1u
#error "Incompatible Mathbits number ABI revision (expected 1)"
#endif
