<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native explicit-locale wide transformation

Exercise the original four `wcsxfrm_l` operands through bundled and user bridges,
with canonical `WChar`, `Size` and live owned `Locale` identities. Reuse the
native C locale factory and ordinary `freelocale` ownership pattern from the
wide comparison fixtures. Darwin includes `wchar.h` before `xlocale.h`; Linux
uses the native POSIX, X/Open and extension declarations in `wchar.h`.

The native query derives the tested capacities. Cover null output, backed empty
and present zero-count views, empty input, insufficient and exact-length
capacities, and enough space for the complete key plus NUL. Compare full native
required length and errno, preserve the original source, and retain destination
canaries outside its offset count-sized prefix. Read transformed elements only
when the native result is below capacity; truncated output is unspecified.

Input, destination and locale leases end with each scalar result, allowing their
ordinary subsequent mutation, transfer and cleanup. The stock header target
retains both origins, C11/C17/C23 and all four standard/feature shards.
