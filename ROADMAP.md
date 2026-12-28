# Roadmap

## v0.1 — bounded, correct numerical text core
- ASCII span lexer and exact normalized descriptors.
- Direct binary32/binary64 nearest-even parse and round-trip Ryu output.
- Checked int64/uint64 and reduced ratios; exact-rational Q64 conversions.
- Portable mode, comparison tests, sanitizer coverage, reproducible amalgamation.

## v0.2 — complex codec and common number ABI
- Exact component decomposition, pure-real/imaginary and real-first forms.
- Direct complex binary32/binary64 parse; finite canonical Ryu pair format.
- Pinned shared Numberwang numeric ABI v1, including complex and rational
  values, wide-integer limbs, fixed-point types and stable dtype IDs.
- ABI layout/include-order and randomized complex parity tests.

## v0.3 — reduce duplicate work
- Benchmark scanner + backend vs direct backend vs libc across realistic lexer,
  telemetry, CSV/JSON, long decimal and midpoint distributions.
- Investigate parsed-decimal backend entry using scanned mantissa/exponent and
  sticky digit information. Keep a proven full-token fallback; never silently
  truncate. Preserve bit parity with the existing backend and independent MPFR
  or exact integer midpoint oracle.
- Explicit strict-JSON grammar profile, optional lexer prefix options for
  unit adjacency; do not weaken default malformed exponent handling.
- Shortest general/fixed notation formatting profile, checked integer output.
- Optional bounded batch parsing (e.g. tensio), measure bytes/sec and error
  reporting semantics.

## v0.4 — widening and ecosystem adapters
- Add radix i128/u128 parsing/formatting on shared limb types; adapt EigenMOO
  native i128 implementation after reviewing its checked arithmetic semantics.
- Caller-supplied large significand accumulator; exact ratio support
  beyond uint64 without adopting an incompatible bigint runtime.
- Big-decimal or rational adapter for Numberwang. No forced heap allocation.
- Coordinated optional Radix integration into Reckon and Hogshead,
  Pigeon and Dyplex.
- Additional target validation: ARM64/NEON, Emscripten, big-endian, MCU scalar.
- Exhaustive sharded binary32 round-trip and expanded adversarial tests;
  long-token fuzzing under libFuzzer and sanitizer instrumentation.
