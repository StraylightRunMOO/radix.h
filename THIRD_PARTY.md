# Third-party code

Radix itself is MIT-licensed. The combined distributable contains the
following pinned, attributed code, with their license texts embedded.

| Component | Pinned upstream | License used |
|---|---|---|
| FFC, C port of fast_float | [kolemannix/ffc.h @ 7ded1cc](https://github.com/kolemannix/ffc.h/commit/7ded1cc961cc725b8cf9dfe0d0762a562716e9d0), source blob `3a802af95e1cc2410dcdf01ea4a030e17b776eb1` | MIT (also offered under Apache-2.0 or BSL-1.0) |
| Ryu formatter, as amalgamated by tidwall/fp | [tidwall/fp @ 852233f](https://github.com/tidwall/fp/commit/852233f9a4910ed4dd26c3cec4bc662c2d65416d), formatter-only extract of fp.c | Tidwall MIT, Ryu BSL-1.0 |
| Ryu original upstream | [ulfjack/ryu](https://github.com/ulfjack/ryu) | BSL-1.0 (also offered under Apache-2.0) |

Maintained by upstream authors, not claimed as original Radix research.
FFC is retained as upstream source in third_party/ffc.h with MIT and other
offered license notices intact. third_party/ryu_format.h is the initial
formatter portion (lines 1 through 1794, i.e. through f2s_buffered) of
tidwall/fp's fp.c, not its parser. The original credit and copyright
comments are preserved. Separate license texts are alongside both files.

The amalgamation renames backend identifiers and adds the RADIX_PORTABLE
configuration. It integrates the backend code but does not alter its
numerical algorithms. The wrapper owns syntax validation, range status
mapping, exact-rational and fixed-point conversion.

## Algorithm references

- Daniel Lemire, *Number Parsing at a Gigabyte per Second* (2021),
  [arXiv:2101.11408](https://arxiv.org/abs/2101.11408).
- [fast_float](https://github.com/fastfloat/fast_float), upstream algorithm
  and implementation.
- Ulf Adams, *Ryū: Fast Float-to-String Conversion*, PLDI 2018,
  [DOI 10.1145/3192366.3192369](https://doi.org/10.1145/3192366.3192369).

## Shared ecosystem ABI

The Mathbits numeric ABI v1 header is maintained in the same Straylight
ecosystem under MIT, not an additional third-party runtime dependency.
`third_party/mathbits/number_abi.h` is a byte-identical vendored copy of
[mathbits @ 9a60e48b2efcf20a68d433b9f8e9c69406db6e21](https://github.com/StraylightRunMOO/mathbits/blob/9a60e48b2efcf20a68d433b9f8e9c69406db6e21/include/mathbits/number_abi.h),
source blob `fc6b0e59e173c54b92fdfddc4a24377b361f316c`. Its MIT notice
and version check are embedded in the distributable header intact.
