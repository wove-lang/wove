<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Signal acceptance and temporary suspension

Both origins use the canonical `SignalSet`, a call-scoped shared set, and raw
native results. `sigwait` requires exclusive integer output; callers block every
signal in the supplied set before waiting. It accepts a pending signal without
running its handler and reports errors through its return value. `sigsuspend`
installs a temporary mask atomically and restores the original mask after a
handler returns, preserving native `-1`/`EINTR` behavior.

The fixture first compares each operation with direct native C using a pending
SIGUSR1, then SIGUSR2. It queues each signal while blocked and confirms that it
is pending before invoking either operation, so no sleeps, timing thresholds,
worker scheduling or empty-set waits are involved. Ordinary Wove helpers retain
shared inputs and exclusive wait output. The native oracle compares raw status
and errno, selected signal, handler selection, consumed pending state, unchanged
input set and the complete restored logical mask without comparing padding.

Every run saves incoming masks and dispositions and refuses preexisting pending
controlled signals. The shared epilogue drains only fixture-owned pending signals
and restores both dispositions and the original mask. Separate runtime paths exit
after preparing one of the two dispositions and with a signal still pending. Native
handlers and their lifetime stay inside the fixture; no Wove callback capability
is implied.
Restored flags are compared with an earlier direct C restore/query, since libc
may normalize private bits when setting an action. Handler identity and the
complete logical action mask still match their original native values. For
example, the [glibc x86-64 wrapper](https://codebrowser.dev/glibc/glibc/sysdeps/unix/sysv/linux/x86_64/libc_sigaction.c.html)
adds its restorer flag during setting; the fixture encodes no private flag values.

C11/C17/C23 profile runs and an O1 ASan/UBSan extension run cover both origins.
Five authored negative cases reject null input to each function, absent or shared
wait output, and a distinct native set declaration. Linux strict ISO retains the
actual Clang hidden-type failure. It checks the missing `sigset_t` reason and
failure status without requiring a fact-probe phase: this opaque type needs no
scalar fact query, so ordinary native compilation can report the error. Linux
execution remains separate CI evidence.
The existing header runner performs all builds and grouped runtime outcomes.

Native contracts: [sigwait](https://man7.org/linux/man-pages/man3/sigwait.3.html),
[sigsuspend](https://man7.org/linux/man-pages/man2/sigsuspend.2.html), and the
[Darwin temporary-mask contract](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/sigsuspend.2.html).

Run `make test-native-signal-waits` with the final compiler.
