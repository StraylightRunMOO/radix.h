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

Initial **measured**, not target, figures: 8,192 moderate-magnitude decimal
tokens × 128 repeats, GCC 14.2, C11, `-O3`, one thread, AMD EPYC 9V74
virtualized Linux host. CPU time; the dataset is reused. Native uses
`-march=native`; portable uses `-DRADIX_PORTABLE` with default architecture.

| Operation | Native ns/token | Portable ns/token |
|---|---:|---:|
| Scan/decompose | 49.64 | 48.90 |
| Full f64 parse | 90.89 | 78.33 |
| libc `strtod` | 85.51 | 88.29 |
| Ryu f64 format | 40.34 | 45.41 |

The first version prioritizes semantics and correctness over winning every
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
existing lexers; existing projects are not modified by this release.

## License and provenance

Radix's own code is MIT. The distributable header incorporates pinned
third-party conversion code with licenses and attribution retained.
See [THIRD_PARTY.md](THIRD_PARTY.md).
