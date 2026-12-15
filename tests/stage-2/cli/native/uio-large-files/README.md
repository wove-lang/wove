<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native large-file vectored I/O

Both bridge origins use the canonical Iovec, IovecBase and sys/types Offset64.
The project bridge imports these types rather than redeclaring their identity.
The existing readonly-gather, exclusive-scatter, count-domain and explicit
no-access contracts remain attached to every original native operand.

The runtime programs compare independent native calls on two private tmpfile
streams. Shared gather lenders include repeated backing; scatter lenders include
an interior mutable cursor and a cursor returned from a genuine mutable helper.
Valid prefix, negative, excessive and zero counts retain original native results
and errno. Short reads compare the initialized suffix and sentinels outside
vector extents. A three-byte sparse write/read proves offsets beyond 32 bits
without large writes. v2 cases preserve minus-one current-position behavior,
NOWAIT and APPEND flags, including native filesystem rejection.

The complete native offset type crosses every helper boundary. Neither opaque
descriptor layout nor native widths are inferred. Canonical File owners retain
cleanup; normal and early returns verify both remembered descriptors are closed
before another allocation can reuse them. No descriptor backing is replaced.

Native prerequisite headers query the original functions, observations and
IOV_MAX under the selected profile without defining features or supplying a
bound. An ineligible runtime fixture is a prerequisite skip; the independent
native availability observations distinguish that from an unavailable API.
Readonly-scatter rejection and short native-array views keep their authored
primary spans. The latter uses an invalid fd, so a failed extent guard cannot
perform I/O on any external resource.
