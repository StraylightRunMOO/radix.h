# Changelog

## 0.2.0 — 2026-12-27
- Full-span complex literal scanner and exact component decomposition.
- Direct complex binary32/binary64 parsing and signed-zero-preserving Ryu output.
- Shared Numberwang numeric ABI v1; radix_complex32/64 and radix_ratio are aliases.
- ABI migration: rebuild consumers of radix_ratio; old struct tag is replaced
  by sl_ratio64, sign is uint8_t, and explicit reserved bytes are zero.
- Complex edge, randomized, locale, layout, include-order and benchmark coverage.

## 0.1.0 — 2026-12-27
- Initial single-header distribution, decimal prefix/full scanner, exact
  normalized decimal descriptor, 64-bit integer/ratio/Q64 conversions.
- Pinned fast_float C parse backend and Ryu finite shortest formatter.
- C99/C11 builds, portable mode, unit/differential/randomized tests, examples,
  benchmark, CMake package, CI and provenance.
