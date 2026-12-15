<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native string duplication

The sanitized C17 fixture calls the bundled `strdup` and `strndup` and
compares five snapshots with independent native calls. These cover an empty
result, a zero bound on nonempty input, truncation within a UTF-8 character,
a native `SIZE_MAX` bound on high bytes and a borrowed subrange. References
are freed separately. Four more calls retain snapshots across input mutation,
later calls and both ordinary and early returns.

The separate controlled recipe preincludes `duplication.h` with
`WOVE_TEST_DUP_TRACK`. Ordinary C object-like aliases route the same public
native call and drop names through fixture functions. Successful calls still
use the actual native allocator. A single pending pointer and exact counters
require all nine original allocations to be released once, before the next call.
The drop deliberately changes errno to check that the adapter preserves the
native call's errno. Two additional calls inject a null result and `ENOMEM`,
including a zero bound. Wove owns each independent
snapshot and sanitizers check its normal and early-return destruction.

The tracked executable also checks both embedded-NUL failures, including a
zero bound. These fatal paths have no live heap owners. Wove rejects null
inputs. In Linux ISO C17 the declarations pass checking and the native calls
retain Clang's missing-declaration error and the public tool diagnostic.

The bridge's ordinary `<stdlib.h>` dependency supplies `free`. An unrelated
oracle header must not be needed to make the lifecycle declaration valid.
The minimal C23 ISO client imports only the duplication calls and their native
`Size`, with neither oracle nor tracking header.
