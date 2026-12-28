#!/usr/bin/env python3
"""Regenerate the distributable header. Python is a maintainer tool only."""
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]
ffc = (root / "third_party/ffc.h").read_text()
# Namespace the upstream identifiers, so a consumer can still use ffc itself.
ffc = ffc.replace("defined(__SIZEOF_INT128__)", "(defined(__SIZEOF_INT128__) && !defined(RADIX_PORTABLE))")
ffc = ffc.replace("#if defined(__SSE2__) ||", "#if !defined(RADIX_PORTABLE) && (defined(__SSE2__) ||")
ffc = ffc.replace("(defined(_M_IX86_FP) && _M_IX86_FP == 2)))", "(defined(_M_IX86_FP) && _M_IX86_FP == 2))))")
ffc = ffc.replace("#if defined(__aarch64__) || defined(_M_ARM64)", "#if !defined(RADIX_PORTABLE) && (defined(__aarch64__) || defined(_M_ARM64))")
ffc = re.sub(r"\b(SV_LIMB_COUNT|sv_rindex)\b", r"RADIX_BACKEND_\1", ffc)
ffc = re.sub(r'\bffc_(\w+)', r'radix_backend_ffc_\1', ffc)
ffc = re.sub(r'\bFFC_(\w+)', r'RADIX_BACKEND_FFC_\1', ffc)
ryu = (root / "third_party/ryu_format.h").read_text()
names = set(re.findall(r'^static\s+(?:inline\s+)?(?:const\s+)?\w+\s+(\w+)\s*[(\[]', ryu, re.M))
names.update(re.findall(r'^#define\s+(\w+)', ryu, re.M))
names.update(re.findall(r'^typedef struct (\w+)', ryu, re.M))
names.add("uint128_t")
# Also offer an explicitly portable Ryu build.
ryu = ryu.replace('defined(__SIZEOF_INT128__) && !defined(_MSC_VER)',
                  'defined(__SIZEOF_INT128__) && !defined(_MSC_VER) && !defined(RADIX_PORTABLE)')
ryu = re.sub(r'\b(' + '|'.join(sorted(names)) + r')\b',
             lambda m: "radix_ryu_" + m[0], ryu)
notices = "\n".join((root / p).read_text().rstrip() for p in (
    "LICENSE", "third_party/fp-LICENSE", "third_party/ryu-LICENSE-Boost"))
parts = ["/* Standalone distribution license notices:\n" + notices + "\n*/\n",
         (root / "src/radix_api.h").read_text().replace(
             "/* RADIX_EMBED_NUMBER_ABI */",
             (root / "third_party/numberwang/number_abi.h").read_text().rstrip()),
         "\n/* Embedded fast_float C port (upstream notices below). */\n"
         "#define RADIX_BACKEND_FFC_IMPL\n", ffc,
         "\n#undef RADIX_BACKEND_FFC_IMPL\n",
         "\n/* Embedded Ryu shortest-round-trip formatter. */\n", ryu,
         "\n", (root / "src/radix_impl.h").read_text()]
(root / "include/radix.h").write_text("".join(parts))
