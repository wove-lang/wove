<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Explicit locale strings

The original two origins retain the case-comparison controls in `strings.h`
on Linux and `xlocale.h` on Darwin. The two collation origins select the actual
`string.h`/`xlocale.h` declarations and the equivalent project bridge. Each
collation executable shares one owned C locale across comparisons and all
transformation capacities. Independent C controls create and release separate
C locales; these cases never change global locale state.

The Wove assertions cover empty and ordinary inputs, required lengths, complete
key bytes including the terminator, comparison signs, zero capacity, and
insufficient capacity. Truncated destination bytes are never read. A sentinel
outside the native destination count checks that the call respects that count.
Three extra invocations share each executable: an excessive buffer count, an
embedded NUL even at zero capacity, and a native `SIZE_MAX` buffer count. Move
and conflicting locale-loan fixtures retain exact Wove source diagnostics.
Bridge declarations are trusted; Clang diagnoses native mismatches when it
compiles the emitted calls. Native Linux calls use the profiles that expose
the real locale declarations.

The collation cases use ASan/UBSan and strict warnings across the existing
C11/C17/C23 and ISO/POSIX/XOpen/extensions contexts. Darwin explicitly includes
`string.h` before `xlocale.h`, as required by those public headers. No new test
group, CI shard, compiler rule or bridge contract is needed.
