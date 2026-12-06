<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Advisory file-lock modes

Both providers expose the same four native flags and the existing descriptor
operation. The caller keeps each descriptor valid and owns closing it. No
function takes ownership, promises atomic conversion, or rewrites status/errno.
All acquisition attempts in this fixture include `LOCK_NB`.

Two independently created files each have an original descriptor, its duplicate,
and a separate open. Native controls compare shared compatibility, failed
exclusive conversion while another shared description exists, exclusive
contention, acquisition through a duplicate, unlocking through that duplicate,
and successful acquisition after release. Invalid descriptor and operation
results retain raw native errno. Flag values come from direct C comparisons.

Normal and early paths close every acquired descriptor. Cleanup then reopens
and acquires each file without waiting before unlinking it, proving no owned
lock survives, including an early exit with a live exclusive lock and duplicate.
Partial setup removes only exclusively created fixture resources. Typed cases
reject noninteger descriptors and operations. Native execution is local to the
host filesystem; network-filesystem and other OS locking semantics remain native.

Darwin default ISO and extension contexts execute the protocol; strict POSIX
and X/Open contexts preserve Clang's hidden-function/flag diagnostics. Linux
native execution remains for the existing header CI group.

[Native flock contracts](https://man7.org/linux/man-pages/man2/flock.2.html)
