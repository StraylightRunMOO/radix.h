# Integration with Straylight

Keep one implementation TU in each executable/library linkage boundary:

```c
#define RADIX_IMPLEMENTATION
#include "radix.h"
```

Other translation units only include the header. Every function is
allocation-free, reentrant and uses borrowed input bytes.

## Reckon

Keep its existing numeric token lexer initially, and pass the exact span to
`radix_parse_f64` instead of copying to a temporary NUL-terminated buffer and
calling strtod. Map OVERFLOW/UNDERFLOW to Reckon's range status, invalid or
trailing to syntax, LIMIT to its resource/range status. Later either let
Radix scan prefixes or share the scanner's result rather than lexing twice.
Unary +/- remains Reckon's grammar decision; lexical sign folding must not
change unary/power precedence.

## Hogshead

Its grammar permits adjoining units (e.g. `3eV`), so first keep its existing
lexer that distinguishes a valid exponent from a unit identifier; pass the
decided numeric span to radix_scan_full.

```c
radix_decimal d;
radix_ratio exact;
radix_status status = radix_scan_full(text, length, &d);
if (status == RADIX_OK) {
    status = radix_decimal_ratio(&d, &exact);
    /* OK: use numerator/denominator and negative as an exact factor.
       LIMIT: explicitly elect to use radix_decimal_f64, mark approximate.
       Other status: report failure. */
}
```

Enforce Hogshead's domain restriction on positive scale values separately.
Exact decimal values such as 2.54 become 127/50, not a truncated binary
approximation. Hogshead's own rationals (e.g. 1|4) remain its grammar.

## EigenMOO / Pigeon

- Keep token classification (integer vs float, bigint suffixes, hexadecimal,
  complex literal syntax) in the language lexer.
- Call radix_parse_i64 / radix_parse_u64 on base-specific digit spans, and
  dispatch range errors to the existing bigint policy.
- For binary32 tensor columns call radix_parse_f32 directly.
- Use radix_format_f64 for reproducible finite literal digits; if the
  language requires a trailing decimal point to distinguish floating literals,
  canonical exponent notation already distinguishes them from integers.
- The fixed-point API provides a common conversion policy for Dyplex; check
  the target width separately before narrowing.

This release does not change any of the client libraries. An optional
build-time integration in each project is the next step; preserve and test
each language's existing syntax and error mapping before replacing a lexer.
