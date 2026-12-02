<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native string duplication

The plain and O3 ASan/UBSan recipes call the real `strdup` and `strndup`
through both provider origins. Each executable compares 35 snapshots with
independent volatile native calls: empty, ASCII, UTF-8, arbitrary nonzero
bytes, and a subrange, with full duplication and native bounds 0, 1, 2, 3,
1024 and `SIZE_MAX`. References are freed separately. Four more calls retain
multiple snapshots across input mutation, later calls, and ordinary or forced
early return. Byte truncation may split UTF-8. Allocation failure remains null.

The separate controlled recipe preincludes `duplication.h` with
`WOVE_TEST_DUP_TRACK`. Ordinary C object-like aliases route the same public
native call and drop names through fixture functions. Successful calls still
use the actual native allocator; a single pending pointer and exact counters
require all 39 original allocations to be released once, before the next call.
The drop deliberately changes errno to check that the adapter preserves the
native call's errno. Two additional calls inject a null result and `ENOMEM`,
including a zero bound. This tests deterministic native-call failure; it does
not claim the real allocator ran out of memory. Wove owns each independent
snapshot and sanitizers check its normal and early-return destruction.

Each positive program also has two separate fixed-array embedded-NUL failure
runs, including a zero bound. These fatal paths have no live heap owners.
Null inputs are rejected by the ordinary Wove checker. Strict GNU C11/C17
keeps authored declarations trusted during checking; actual calls retain
Clang's missing-declaration error and the public native-tool diagnostic.
C23 ISO and the POSIX, X/Open and extension profiles exercise native calls.
Darwin's four selected profiles exercise all three C modes. Cross-target
objects are compile evidence; the Linux header CI jobs provide GNU runtime.

The bridge's ordinary `<stdlib.h>` dependency supplies `free`; an unrelated
oracle header must not be needed to make the lifecycle declaration valid.
The minimal C23 ISO client imports only the duplication calls and their native
`Size`, with neither oracle nor tracking header, under both provider origins.
