<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Owned signal descriptions

Both bridge origins copy the selected libc description into independent optional
bytes. A missing result remains absent; native locale text is not hardcoded.
Normal signal values and zero, negative and maximum native-int inputs compare
presence, complete bytes and seeded errno with immediate native reference calls.
The reference text is copied before subsequent native calls can invalidate it.

Each Wove result passes through an ordinary returning helper and is retained
across later strsignal/strerror calls and a later Wove snapshot. Normal and early
paths release every fixture-owned reference copy. This does not make the native
calls concurrent or signal-handler-safe; callers coordinate libc/locale state.

Darwin uses all four selected profiles; Linux execution selects POSIX, X/Open
and extension contexts. No Linux ISO availability claim is made by this slice.
[Native strsignal contract](https://man7.org/linux/man-pages/man3/strsignal.3.html)
