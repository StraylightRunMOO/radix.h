# radix.h

[![CI](https://github.com/StraylightRunMOO/radix.h/actions/workflows/ci.yml/badge.svg)](https://github.com/StraylightRunMOO/radix.h/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Standard: C99/C11](https://img.shields.io/badge/standard-C99%20%2F%20C11-blue.svg)](#build)

**Bounded, locale-independent numeric text ↔ binary conversion for C.**
Because an inch should not change length when somebody changes the system locale.

Radix is the numeric front end for the Straylight ecosystem: lexers, expression
engines, unit conversions, simulation inputs, data loaders, and embedded tools.
It preserves the decimal as a decimal until you actually ask for a binary float.

- One distributable header, C99/C11, one implementation translation unit.
- Explicit byte spans; no NUL terminator, libc numerical parser, or locale dependency.
- Allocation-free, reentrant calls. No global mutable state.
- Exact decimal decomposition and reduced unsigned-magnitude rational conversion.
- Correctly rounded binary32 and binary64 using a pinned C port of **fast_float**
  (Eisel–Lemire and exact fallback); binary32 is not converted via binary64.
- Shortest round-trip floating-point significands via **Ryu** in canonical
  scientific notation.
- Checked signed/unsigned 64-bit integer parsing in bases 2–36.
- Exact-rational fixed-point conversion with ties-to-even rounding.
- Direct binary32/binary64 complex number parsing and formatting.
- Common [Mathbits numeric ABI v1](https://github.com/StraylightRunMOO/mathbits/blob/9a60e48b2efcf20a68d433b9f8e9c69406db6e21/docs/NUMBER_ABI.md) storage types and dtype IDs.
- Explicit status/error contracts; signed zero and representable subnormals.
- Optional portable backend; no compulsory SIMD or native 128-bit integer type.

## Quick start

Copy [include/radix.h](include/radix.h) into your project, with its embedded
license notices. Define `RADIX_IMPLEMENTATION` in exactly one C translation unit.

```c
#define RADIX_IMPLEMENTATION
#include "radix.h"
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    const char text[] = "2.54e-2*length";
    radix_decimal d;
    radix_ratio exact;
    double value;
    char buf[RADIX_FORMAT_CAP];

    if (radix_scan(text, sizeof(text) - 1, &d) != RADIX_OK ||
        radix_decimal_ratio(&d, &exact) != RADIX_OK ||
        radix_decimal_f64(&d, &value) != RADIX_OK ||
        radix_format_f64(value, buf, sizeof(buf), NULL) != RADIX_OK)
        return 1;

    printf("exact: %" PRIu64 "/%" PRIu64 "\n",
           exact.numerator, exact.denominator);
    printf("binary64: %s\n", buf);
    printf("remaining: %s\n", text + d.length);
    return 0;
}
```

```sh
cc -std=c99 -pedantic -Wall -Wextra -Werror -O2 -Iinclude example.c -lm
./a.out
# exact: 127/5000
# binary64: 2.54E-2
# remaining: *length
```

If you only want a float:

```c
double value;
radix_status status = radix_parse_f64("3.141592653589793", 17, &value);
```

## Complex numbers (v0.2)

```c
mb_complex64 z;
char buf[RADIX_COMPLEX_FORMAT_CAP];

if (radix_parse_c64("3 + 2i", 6, &z) == RADIX_OK &&
    radix_format_c64(z, buf, sizeof(buf), NULL) == RADIX_OK) {
    puts(buf); /* 3E0+2E0i */
}
```

Accepted examples: `i`, `-i`, `3j`, `3 + 2i`, `3 - i`,
`2.5e-3 - 7e2i`, and `3.14`. The complex codec accepts ASCII spaces and
tabs outside decimals and around signs; the imaginary suffix must be
adjacent to its coefficient. Lowercase `i` and `j` are accepted; output
always uses `i`. It is a full-span literal codec, not an expression
evaluator: `2i+3`, `3+2*i`, mixed nested signs, parentheses, nonfinite
values and embedded NUL are not accepted. Each component is bounded by
RADIX_MAX_TOKEN, and the entire span by RADIX_MAX_COMPLEX_TOKEN.

`radix_scan_complex_full` retains the unsigned exact decimal descriptor
and a separate sign for each component. This allows `3 - 2i` to preserve
the exact source spans without inventing a signed contiguous token.
Implicit zero and unit magnitudes borrow static spans. Use regular
decimal-to-ratio conversion on each magnitude and apply its component sign.

Both binary widths are converted **directly**, including subnormal and
nearest-even midpoint cases. Missing components are positive zero.
The canonical format always includes both components to preserve each
signed zero, even `-0E0-0E0i`. Range errors write the whole converted
pair, with overflow taking precedence over underflow-to-zero. Other
errors leave the output untouched.

### Shared numeric ABI

Radix embeds a byte-identical copy of Mathbits'
[`number_abi.h`](https://github.com/StraylightRunMOO/mathbits/blob/9a60e48b2efcf20a68d433b9f8e9c69406db6e21/include/mathbits/number_abi.h).

- `radix_complex32` = `mb_complex32` (8 bytes)
- `radix_complex64` = `mb_complex64` (16 bytes)
- `radix_ratio` = `mb_ratio64` (24 bytes; sign byte and zeroed reserved bytes)
- `mb_dtype` is a fixed uint32_t type ID with an explicit element-size map.

The ABI also defines portable low/high-limb i128/u128 storage, raw F16/BF16
bits, fixed-point raw types, and standard integer/float aliases. No
runtime arithmetic or VM representation is imposed on client libraries.
No external include is required; compatible Mathbits and Radix headers
can be used in either order. Incompatible revisions are compile errors.

**Migration from v0.1:** rebuild clients using `radix_ratio`.
Its typedef name and named numerator/denominator/negative fields remain,
but it is now an alias of `mb_ratio64`, with a uint8_t sign and explicit
reserved bytes. Code using the old `struct radix_ratio` tag or assuming
its old layout needs updating. Initialize aggregates with `{0}` and
assign fields (or fully initialize the new reserved bytes). This is not
a stable on-disk format, nor permission to alias complex structs as
scalar arrays.

## API

| Function | Contract |
|---|---|
| `radix_scan` | Read one decimal token prefix; return its consumed length and normalized descriptor. |
| `radix_scan_full` | Require the entire byte span to match. |
| `radix_decimal_f32 / f64` | Convert a descriptor to the requested IEEE format. |
| `radix_parse_f32 / f64` | Scan the entire span and convert. |
| `radix_decimal_ratio` | Exact reduced rational when representable by the bounded algorithm. |
| `radix_decimal_q64` | Exact-rational signed fixed point, 0–63 fractional bits, nearest-even. |
| `radix_parse_i64 / u64` | Full-span integer conversion, explicit base 2–36. |
| `radix_format_f32 / f64` | Finite shortest round-trip significand in scientific notation. |
| `radix_scan_complex_full` | Exact signed-magnitude complex decomposition. |
| `radix_complex_decimal_c32 / c64` | Convert the two components directly. |
| `radix_parse_c32 / c64` | Parse a full complex literal into a shared ABI value. |
| `radix_format_c32 / c64` | Canonical finite complex output, including both zero signs. |
| `radix_status_string` | Human-readable diagnostic. |

The complete ownership, lifetime, alignment, aliasing, threading, and error
contract is documented in the header. A scanned descriptor borrows the input
span. Keep it alive and unchanged until all conversions are done. Do not
construct descriptors manually.

### Decimal grammar

```text
[+-]?(digits[.digits?]?|.digits)([eE][+-]?digits)?
```

ASCII only. No whitespace, thousands separators, NaN/Inf, hexadecimal floats
or underscores. Leading plus, leading/trailing decimal point, and leading
zeros are accepted. An exponent marker commits to exponent syntax: `1e` is
invalid, not the prefix `1`. A language's lexer can choose a smaller span
when adjoining identifiers are permitted (e.g. `3eV` in Hogshead).

Maximum token length is 4,096 bytes. Leading and trailing significand zeros
are normalized; the original text remains available for long mantissas or
exponents. A descriptor with `fits_u64 == false` or
`exponent_exact == false` must not be treated as a complete integer
decomposition. The exponent is saturated for enormous exponents (the exact
text is retained). See [DESIGN.md](docs/DESIGN.md).

### Range and precision

- Binary float conversion uses nearest-even with IEEE binary32/binary64
  layouts and a normal FP environment (round-to-nearest; no flush-to-zero,
  denormals-are-zero, fast-math, or nonstandard excess precision).
- Finite representable subnormals are successes. Overflow writes signed
  infinity; underflow-to-zero writes signed zero. Both return explicit
  error statuses. Invalid syntax leaves the output unchanged.
- Exact rational conversion does **not** fall back to floating point.
  If the normalized significand or reduced ratio cannot fit the supported
  uint64 representation, it returns `RADIX_LIMIT`. This is deliberately
  conservative for very long significands.
- Q64 inherits that exact-ratio limit. Its output is raw signed integer
  storage; interpret as `raw * 2^-fraction_bits`. A Q16.16 application can
  also enforce its own int32 range when narrowing.
- Shortest means shortest number of significant digits needed for a
  round-trip. The canonical scientific spelling is not always the shortest
  possible text (`1E0` rather than `1`). Set aside 32 bytes including NUL.
  NaN and infinity formatting returns `RADIX_NONFINITE`; signed zero round
  trips. Buffer-too-small reports the required non-NUL length and writes no
  partial text.
- Integer parsing accepts no implicit `0x`/octal prefixes; supply the base
  and span yourself.

## Build

No runtime dependencies beyond the C library and standard math support.
No generator, external header, network fetch, package manager, or Python
installation is needed for consumers.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DRADIX_BUILD_BENCHMARKS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/radix_lexer
./build/radix_fixed
./build/radix_complex
./build/radix_bench
cmake --install build --prefix "$PWD/install"
```

Or:

```sh
make test examples
make bench CFLAGS='-O3 -march=native' BUILD=build-native
make test STD=c99 CFLAGS='-O2 -DRADIX_PORTABLE' BUILD=build-portable
make test CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' BUILD=build-san
```

CMake options: `RADIX_C_STANDARD=99|11`, `RADIX_PORTABLE`,
`RADIX_BUILD_EXAMPLES`, `RADIX_BUILD_BENCHMARKS`, `RADIX_SANITIZE`, and
`BUILD_TESTING`. CMake packages export the header-only target
`radix::radix`; your application still defines the implementation macro in
one C translation unit. `RADIX_PORTABLE` disables selected SSE2/NEON and
native 128-bit code paths; the compiler may of course optimize scalar C.

## Performance

v0.2 **measured**, not target, figures: 8,192 moderate-magnitude decimal
tokens × 128 repeats, GCC 14.2, C11, `-O3`, one thread, AMD EPYC 9V74
virtualized Linux host. CPU time; the dataset is reused. Native uses
`-march=native`; portable uses `-DRADIX_PORTABLE` with default architecture.

| Operation | Native ns/token | Portable ns/token |
|---|---:|---:|
| Scan/decompose | 47.62 | 49.03 |
| Full f64 parse | 79.82 | 73.68 |
| libc `strtod` | 87.47 | 83.19 |
| Ryu f64 format | 38.60 | 38.24 |
| Full c64 parse (pair) | 167.60 | 150.68 |
| Ryu c64 format (pair) | 95.10 | 105.54 |

Complex timings are per pair, not per component; the benchmark combines
two scalar samples, verifies their parsed values, and then times complete
complex parse/format calls. The implementation prioritizes semantics and correctness over winning every
benchmark. The public parser scans before invoking the independently
implemented conversion backend; the extra pass costs time. These single-run
numbers are not statistically stable architecture comparisons, nor a
claim of universal superiority to libc. See [ROADMAP.md](ROADMAP.md).

## Ecosystem

- [EigenMOO](https://github.com/StraylightRunMOO): bounded numeric spans,
  signed zeros and integer/bigint dispatch without C-locale assumptions.
- [Reckon](https://github.com/StraylightRunMOO/reckon.h): use the same
  floating-point literal semantics in expression compilation.
- [Hogshead](https://github.com/StraylightRunMOO/hogshead.h): exact scale
  factors when available instead of prematurely rounding to doubles.
- Pigeon / mathbits / tensio: consistent scalar and textual tensor codecs.
- Dyplex: decimal-to-integer fixed-point input without double rounding.

[Integration notes](docs/INTEGRATION.md) explain how to wire this into
existing lexers; Mathbits now publishes the common ABI; the other client libraries are not modified by this release.

## License and provenance

Radix's own code is MIT. The distributable header incorporates pinned
third-party conversion code with licenses and attribution retained.
See [THIRD_PARTY.md](THIRD_PARTY.md).

Optional [unit lexer profile](include/radix_units.h):
`radix_scan_unit_prefix` allows a unit suffix such as `3eV` without relaxing
the strict ordinary decimal grammar. Include this small adapter separately
when needed.

### Wide integers and batches

Include `radix_wide.h` for C99 portable `mb_u128`/`mb_i128` parsing and
formatting in bases 2–36. Signed values are two's-complement bit patterns;
no compiler-specific 128-bit integer type or implicit base prefixes.
Formatting uses lowercase digits and `RADIX_WIDE_FORMAT_CAP` bytes suffice
(including NUL). Parse overflow leaves outputs unchanged.

`radix_batch.h` exposes F32/F64 span batches with one status per element,
no allocations, and the existing scalar range semantics (signed infinity
or zero). This is a scalar baseline, not a claimed SIMD acceleration.
