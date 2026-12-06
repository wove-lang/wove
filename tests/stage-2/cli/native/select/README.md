<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Descriptor readiness and signal-mask waits

Both installed bundled and equivalent project providers use an opaque `fd_set`
and canonical `Timeval`, `Stamp` and `SignalSet` from their existing providers.
`FD_ZERO` initializes storage. Every `FD_SET`, `FD_CLR` and `FD_ISSET` index must
be nonnegative and below native `FD_SETSIZE`; the fixture checks valid boundary
indices and validates every acquired descriptor before using a macro. Descriptors
remain caller-owned. Native status, errno and readiness counts are preserved.

When any descriptor-set pointer is nonnull, `count` (`nfds`) must not exceed
`FD_SETSIZE`, the storage capacity of this fixed record. The count limits the
indices examined; it does not allocate or extend the set.

Two disjoint private pipes keep the Wove operation and independent C reference
separate. Controls cover empty read sets, writable sets, exceptional sets,
cleared sets, queued readability, null timeout with already-ready input, a
positive timeout with no descriptors, and invalid bounds with all pointers null.
Logical bits are remapped between the independent descriptors; opaque padding
is never compared. Successful `select` timeout mutation is compared to the same
native call, without assuming that Linux and Darwin mutate it alike. Error
outputs remain unspecified. No elapsed-time assertions or external network.

`pselect` covers all-present pointers, independent null shapes, shared const
`Stamp`, and canonical empty and temporary signal masks. The private native
signal control saves caller state, refuses preexisting pending SIGUSR1, blocks
only the calling thread, queues with `pthread_kill(pthread_self(), ...)`, and
compares Wove and native C EINTR/delivery results. It checks logical restored
mask membership rather than `sigset_t` padding. Cleanup drains only an owned
pending signal, restores saved disposition/mask and closes each descriptor once.
Normal, early and forced first-pair setup exits exercise resource ownership.

Darwin `FD_COPY` uses disjoint shared-source/mutable-target loans and preserves
source bits. Its native-only public `<strings.h>` include works in both origins;
strict POSIX/XOpen contexts keep Clang's unavailable `FD_COPY` or `bcopy` diagnostic. Linux
ISO contexts retain actual Clang diagnostics for hidden `pselect` declarations.
No feature flags are forced. Type controls preserve canonical records and reject
shared mutable-set operands and overlapping mutable loans. Extension contexts
also run optimized AddressSanitizer/UndefinedBehaviorSanitizer controls.

Local native execution is Darwin arm64. Linux execution belongs to the existing
header CI target; provider presence is distinct from full libc coverage.

[POSIX select/pselect contracts](https://man7.org/linux/man-pages/man3/pselect.3p.html)
and [Darwin descriptor sets](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/select.2.html)
