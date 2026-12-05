<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Signal masks and pending sets

The bundled and project bridges use actual `sigset_t`: Darwin's native integer
alias and Linux's complete opaque record. Ordinary Wove helpers forward the
shared and mutable loans introduced by #2079; they are retained as real helper
boundaries. Each C17 sanitizer build is reused for normal, pending-signal early
return and live-worker early return.

The native oracle records direct `sigprocmask` and `pthread_sigmask` results,
errno, prior masks and resulting masks, then restores the same starting state
before the Wove call. It compares logical membership rather than padding.
Both nullable slots are independent; cases include all four shapes, invalid
`how`, and null-input queries. Failure output is never inspected.

The fixture installs its own SIGUSR1 handler only after refusing preexisting
controlled pending signals. It blocks and raises SIGUSR1, compares the full
pending set with C, checks pending/delivery transitions, and restores the original
mask and action. All process-mask operations finish before worker creation.
The condition handshake proves that a main-thread `pthread_sigmask` change does
not change the worker's inherited mask. Common cleanup releases and joins the
worker and drains only the fixture's controlled pending signal before restoring
native state, including both early returns.

Six source controls reject a null required pending output, shared output,
floating `how`, a different Wove declaration with the same native spelling,
overlapping input/output loans, and readonly-helper escalation. Full authored
locations and the earlier overlapping loan remain part of the expectations.
The fixture does not attempt stored-reference transport or expose Wove signal
callbacks, thread handles or synchronization storage.

Darwin exercises ISO/POSIX/X/Open/extension contexts in C11/C17/C23. Linux
exercises the POSIX/X/Open/extension contexts and requires original Clang
sigset_t diagnostics in strict ISO. Native execution is local Darwin; Linux
execution remains the existing header CI group. Run `make test-native-signal-masks`
with the normal final compiler, or select `TEST_COMPILER` explicitly for a
qualified candidate. Link requirements use the public `ldlibs` profile.
