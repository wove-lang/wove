<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Exercise the stdin/stdout unlocked byte functions and six fixed-stream lock
bindings through the stock installed bundled/project header runner. POSIX C17,
O1, pthreads, ASan and UBSan apply to both origins. Both native platform branches
are registered; actual execution is reported separately.

The runtime owns these streams throughout the process. The fixture never closes,
reopens or redirects either stream. A normal process receives `A`, NUL, `B` on
stdin and produces exactly `A`, NUL, `B`, `!` on stdout. Native byte conversion,
single character-argument evaluation, NUL versus EOF, native errno/EOF indicators
and ordinary internally locked output are checked while both locks are held.
The early-work process skips I/O, releases every acquired level and verifies its
first input byte remains unread.

Acquire stdin before stdout and release in reverse order. A joined nonblocking
native worker independently observes each runtime stream while held, after one
recursive release and after the final release. The worker releases only its own
successful acquisition and joins before its local observation expires. Each
successful try adds exactly one matching release to the common epilogue.

The six lock aliases use the existing fixed native function-operand contract,
the same mechanism as the default floating-point environment aliases. The
unlocked byte functions use the existing macro-invocation contract. This fixture
introduces no Wove File owner, retained Wove pointer or native handle return.

Separate check-only cases reject an unsigned character value and an extra Wove
argument at a fixed native stream operand. Both origins retain exact diagnostic
reasons and authored spans. These rejected cases execute no native operation.
