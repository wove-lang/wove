<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# One-input stdlib text conversions

The bundled stdlib provider and equivalent project header declare the actual one-input `a64l` and `rpmatch` calls. Both use the existing checked, call-scoped C-string copy. `a64l` returns canonical native `Long`; `rpmatch` keeps the signed `i32` outcomes 1, 0 and -1.

`a64l.wove` exercises every alphabet range, little-endian digit order and empty, single-digit, multi-digit and six-digit inputs, using values within signed 32-bit range. Every value is checked against an independent native call. No invalid alphabet, overflowing six-digit result or `l64a` static buffer is involved.

`rpmatch.wove` runs in a single-threaded test process. Its native helper saves an owned copy of the complete current locale, selects C, serializes the Wove/native response checks, then restores and verifies the saved locale before freeing it. Ordinary mismatches return through the cleanup path. Yes, no, unrecognized and empty inputs keep their distinct native results.

The stock four-shard header runner supplies C11/C17/C23 and ISO/POSIX/XOPEN/extension contexts. Both bridge origins use identical flags, optimized ASan/UBSan execution and native oracles. Darwin default ISO exposes extensions; explicit `_ANSI_SOURCE` cases test strict hiding. Darwin POSIX/XOPEN hide `rpmatch`. On glibc, `a64l` needs XOPEN/default-source visibility and `rpmatch` needs default-source visibility. Hidden calls must fail in Clang with the original trailing native-tool diagnostic; no Wove header/prototype audit is added. Encoded platform cases are not evidence that an unrun host has been tested.

Native references: [a64l](https://man7.org/linux/man-pages/man3/a64l.3.html), [rpmatch](https://man7.org/linux/man-pages/man3/rpmatch.3.html).
