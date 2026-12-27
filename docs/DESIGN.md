# Design and contracts

## Architecture

```text
bounded byte span
  -> Radix ASCII grammar / scan & normalize
     -> exact decimal descriptor / original borrowed span
        -> checked integer/rational/fixed point
        -> fast_float C backend -> binary32 or binary64
binary32 or binary64
  -> Ryu -> shortest round-trip scientific spelling
```

The scanner is the policy layer. It determines syntax and prefix length,
retains the original token, tracks the sign, strips leading/trailing
significand zeros, and checks unsigned accumulation before each multiply.
Its working state is constant-sized. Neither the scanner nor the numeric
conversion backend assumes a byte beyond the supplied span is readable.

For nonzero, normalized mathematical value is
`sign * significand * 10^exponent10`. If the significand overflowed, its field
is zero and `fits_u64` is false. The descriptor records significant digit
count and retains the exact original token. If explicit exponent magnitude
exceeds 1,000,000, the scanner saturates its magnitude before normalization
and clears `exponent_exact`. The float converter classifies these extreme
orders as range failures without passing them to the backend. Zero has an
exact normalized exponent of zero regardless of its spelling.

Exact ratio conversion removes factors of two and five before multiplying
the denominator; it does not falsely claim an approximation is exact.
Its input is restricted to a normalized uint64 significand; even a huge
significand reducible to a small fraction may return LIMIT. This deliberately
avoids creating a second bigint implementation.

Fixed-point conversion uses binary long division on a reduced ratio,
maintaining a uint64 quotient and remainder. It doubles the remainder
without overflow: if r >= d-r, subtract d-r and emit a one; otherwise add
r to itself. After the requested fractional bits, compare r against d-r
to determine nearest-even rounding. Sign application handles INT64_MIN
explicitly. No binary float detour.

## Float parsing and formatting

The actual finite conversion is the pinned C fast_float implementation.
Conservative decimal magnitude tests handle extremes first; zero preserves
its explicit sign. The backend's fast path, wide integer product path and
long-decimal fallback handle the remaining cases. See fast_float and
Eisel–Lemire documentation in THIRD_PARTY.md. Binary32 is converted
directly, to avoid double rounding around half-ULPs.

Ryu's f2s/d2s formatters generate round-trip significant digits without
using locale-sensitive printf or requiring the reverse parser. Formatting
is deliberately scientific-only in v0.1. Ryu's internal assertions express
algorithm invariants rather than public API input validation.

IEEE layouts and typical host integer/floating endian correspondence are
required. Runtime FP environment is round-to-nearest with gradual
underflow; compile without fast-math or excess precision. The implementation
rejects incompatible float widths/mantissas/exponent ranges at compile time;
these checks do not certify every exotic platform's bit layout. Numeric
parsing does not change any process locale or FP state.

## Complexity

Scanner O(token bytes), constant extra storage. Backend float conversion
has a common short-token path and a bounded exact fallback. Formatting has
bounded time/storage by binary format and output size. Fixed conversion
uses at most 63 quotient iterations. No claimed worst-case platform timing.

## Maintenance

`include/radix.h` is generated and checked in. It is the only file users
need to copy. The generator namespaces upstream identifiers, embeds
license texts, and wires a switch for scalar arithmetic/specific SIMD
backends. It is a maintainer tool only. The upstream FFC source includes
additional internal functionality (not part of the Radix public API);
prefixed backend symbols are private implementation details and not an ABI.

## Complex literal codec and numeric ABI (v0.2)

The complex codec is deliberately full-span and real-first. It parses a
coefficient as an unsigned scalar descriptor with an external sign. This is
necessary for text such as `3 - 2i`, where the minus sign and coefficient
are not contiguous. The implicit +/-i coefficient borrows a static "1"
and the missing component borrows "0". Every explicit magnitude points
into the supplied input. Component conversion applies the sign after
nearest-even magnitude conversion, preserving negative zero and infinity.
An overflow in either component wins over underflow-to-zero; the complete
pair is committed only after both conversions have a value-producing status.

Formatting always emits the two components separately via Ryu, appending
an explicit separator and imaginary-unit suffix. This avoids loss of
signed-zero components, accidental re-parsing as an integer, or conversion
via a wider floating-point type. Buffer errors never write partial text.

Radix's complex and ratio typedefs alias the canonical
[Mathbits numeric ABI](https://github.com/StraylightRunMOO/mathbits/blob/9a60e48b2efcf20a68d433b9f8e9c69406db6e21/docs/NUMBER_ABI.md).
The embedded header is identical to the canonical file and checks
incompatible versions regardless of include order. The ABI specifies
native-endian value layouts and storage IDs, not a serialized bitstream,
VM representation, tensor shape/strides or owning-object ABI. External
clients with split-complex or packed/untyped storage need actual layout
adapters rather than unsafe pointer casts.
