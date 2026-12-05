<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Pathname components

The installed bundled `<libgen.h>` and equivalent project bridge use the same
mutable byte inputs and native oracle. `probe.wove` compares both `basename`
and `dirname` with direct native calls: presence, exact returned bytes, every
input mutation and the immediately captured `errno`.

Cases include an empty live buffer, an ordinary component, dot and dot-dot,
root, exactly two leading slashes, repeated separators, trailing slashes,
nested paths, UTF-8 bytes and a long pathname. The double-slash and long-path
results follow the selected libc, including native absence; no fixed platform
result or private compiler capacity is assumed. The fixture's C snapshots
have a separate explicit bound larger than all its inputs.

Snapshots survive input overwrite, subsequent calls and destruction of a helper's
local input. No filesystem entries are created. Null inputs are deliberately
excluded. Shared/immutable input, wrong element types, null and a conflicting
named loan have authored diagnostic spans. Both origins run C11, C17 and C23
in ISO, POSIX, X/Open and extension profiles; the extension C17 case also runs
with O3, ASan and UBSan.

Run the existing group with `make test-native-libgen`. The normal shared final
compiler is used, or select `TEST_COMPILER` explicitly for a qualified candidate.
