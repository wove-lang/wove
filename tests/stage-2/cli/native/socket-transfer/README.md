<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Connected byte transfers use two independent private Unix stream socket pairs,
one for Wove and one for the direct C reference. The reference sends its own
authored binary payload, independently of Wove’s input view or pointer adapter. No filesystem socket names,
external peers, sleeps or network services are involved. The fixture toggles
and restores nonblocking policy only on its receive endpoints, then compares
binary sends, zero counts with queued stream data, a nondestructive peek,
partial consumption, short WAITALL after write shutdown, EOF, invalid descriptors,
raw errno, unchanged input and complete output guards. `MSG_DONTWAIT` is selected
by the existing socket constant group; this protocol uses portable descriptor
nonblocking policy, MSG_PEEK and MSG_WAITALL.

Every acquired descriptor closes once. A forced exit after the first pair and
an early Wove return with queued data retain cleanup checks. Positive byte-bound
failures acquire no descriptors; shared output and a built-in count reject at
explicit authored operands. The same declarations and controls run through
bundled and project providers in C11/C17/C23 feature profiles and an optimized
sanitizer context. Test return codes distinguish setup (1–3), flags/nonblocking
(10–13), send/zero/peek/short/EOF/native errors (14–23), and changed input (24).
