# Integration with Straylight

Keep one implementation TU in each executable/library linkage boundary:

```c
#define RADIX_IMPLEMENTATION
#include "radix.h"
```

Other translation units only include the header. Every function is
allocation-free, reentrant and uses borrowed input bytes.

## Shared numeric ABI

Mathbits is now the canonical provider of
[`number_abi.h`](https://github.com/StraylightRunMOO/mathbits/blob/9a60e48b2efcf20a68d433b9f8e9c69406db6e21/include/mathbits/number_abi.h).
The Radix header embeds the same definition; linking both libraries
requires no type conversion for `mb_complex32`, `mb_complex64` and
`mb_ratio64`. No additional runtime or header dependency is introduced.

For FFT interfaces and tensors, map the canonical types to each
backend's actual storage. For example, Notorious-FFT takes split real
and imaginary scalar arrays; read the appropriate struct members into
caller-owned arrays if an interleaved adapter is needed. For Tensio, map
Safetensors C64 to MB_DTYPE_COMPLEX_F32 and C128 (where supported) to
MB_DTYPE_COMPLEX_F64, explicitly; do not cast numeric dtype IDs. Do not
dereference an unrelated struct or scalar pointer to access a complex
struct array. Use actual typed objects, field-wise conversions, or
documented memcpy and endian handling.

## Reckon

Keep its existing numeric token lexer initially, and pass the exact span to
`radix_parse_f64` instead of copying to a temporary NUL-terminated buffer and
calling strtod. Map OVERFLOW/UNDERFLOW to Reckon's range status, invalid or
trailing to syntax, LIMIT to its resource/range status. Later either let
Radix scan prefixes or share the scanner's result rather than lexing twice.
Unary +/- remains Reckon's grammar decision; lexical sign folding must not
change unary/power precedence.

For complex expressions, `3+2i` must remain a real literal, addition,
and imaginary literal, not a single greedily parsed complex token.
Each language's lexer decides whether an `i` suffix or imaginary-unit
symbol is permitted; use Radix for coefficient parsing. Full-span Radix
complex parsing is for text import, not expression grammar. The typed
IR, promotion, and actual arithmetic belong to Reckon and Mathbits.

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

Mathbits now publishes the canonical ABI, but the other client libraries
have not been modified. An optional
build-time integration in each project is the next step; preserve and test
each language's existing syntax and error mapping before replacing a lexer.

### Unit-adjacent numeric prefixes

Include the optional `radix_units.h` adapter when your grammar permits a
unit immediately after a coefficient. `radix_scan_unit_prefix("3eV",3,&d)`
returns the one-byte decimal prefix, while ordinary `radix_scan` rejects
that span as a malformed exponent. The adapter consumes a valid exponent
(`3e-2m` consumes four bytes) and otherwise leaves e/E to the unit lexer.
It deliberately does not validate the remainder. Never use it for full
numeric fields or for Reckon's strict expression grammar. The standalone
`radix.h` is unchanged; no extra implementation macro is needed.
