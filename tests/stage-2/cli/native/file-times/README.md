<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native file-time pairs

The bundled and authored providers share the canonical `Timeval` type. Native
file descriptors remain caller managed. The three functions borrow the first
two records for one call, or accept explicit null for current time. Ordinary
mutable helpers populate the original native array; shared helpers forward it
without changing the canonical element identity, storage or call-scoped loan.

The aggregate uses exclusively created files and relative symlinks. Independent
native calls compare raw status/errno and timestamp effects, including invalid
microseconds, absent paths and invalid descriptors. Out-of-range microseconds
follow the native status and normalization rather than assuming rejection. `utimes` through a symlink
changes its target; `lutimes` changes only the link. Path traversal may update
the link access time according to the native filesystem policy; the independent
C control determines whether it stays unchanged or falls inside native clock
observations. Its modification timestamp remains unchanged. See the Linux
[kernel pathname lookup notes](https://www.kernel.org/doc/html/next/filesystems/path-lookup.html#updating-the-access-time). Null is bracketed by native
clock observations rather than an elapsed-time assertion. Explicit timestamps
are compared with a native reference on the same filesystem. A third input
record is retained as a canary, and all input fields stay unchanged. Every
operation tests both an exact two-record view and a larger three-record view
through the same ordinary helper.

Normal and early paths close/unlink every acquired fixture resource. Short-pair
runs create no files or descriptors and must report the Wove extent failure
before native entry. Separate source cases retain array-element, descriptor-type
and shared-loan diagnostics. The selected extension C17 context uses ASan/UBSan;
no cross-SDK availability or Linux local execution is claimed.
