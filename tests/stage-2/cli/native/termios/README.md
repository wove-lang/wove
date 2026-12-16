<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The bundled C17 control fixture runs twice from one build. The normal run
checks terminal operations, argument order, status and errno. Both runs
verify cleanup after partial setup and after releasing the owned PTY,
including an early return.

The normal run also opens a master with `posix_openpt(O_RDWR | O_NOCTTY)`,
calls `grantpt` and `unlockpt` on that descriptor, then closes it before
checking the three results.

Strict ISO cases check selection of `tcgetsid` and the diagnostic for a
wrong descriptor type. Linux also checks the session call without requiring
a visible native declaration. With extensions, Clang selects the session
run when the declaration is available. The child compares native session
IDs and checks its PTY cleanup. The parent waits and checks its own state.
