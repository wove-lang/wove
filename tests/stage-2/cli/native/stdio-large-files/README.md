<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native large-file streams

The bundled fixtures call the original fseeko64, ftello64, fopen64, tmpfile64
and freopen64 names. Offset64 is the canonical native off64_t from fcntl.h;
File retains its existing fclose ownership and consume-on-reopen contract.
Ordinary off_t counterparts exercise the same native observations separately.
A Linux ISO C17 control checks fopen and tmpfile without requiring the POSIX
offset declarations used by the other stream fixtures.

Seek/tell compare full native positions beyond UINT32_MAX while both file sizes
remain zero. Negative offsets and nonseekable pipes preserve native failures,
errno and indicators; the pipe's unread byte remains usable afterward.
Constructors compare native results, errno and small binary I/O. Normal and
early returns release acquired descriptors before another allocation can reuse
them. Missing-path opens acquire no owner.

Reopen compares explicit names, null filenames and missing paths against real
native calls, preserving identity, indicator reset, errors and replacement
ownership. Failed replacement closes the old descriptor; neither implementation
touches the invalidated FILE again. The native reference closes its replacement,
and the Wove result alone owns its replacement. Static diagnostics protect the
consumed original and the native offset/nonnull-stream argument contracts.

Named files live only beneath an exclusively created fixture directory in the
staged build tree; cleanup removes only recorded names after owner cleanup.
The tests never write at the large offset or allocate a large data file.

The C17 large-file64 profile probes each explicit operation for availability.
Explicit _LARGEFILE64_SOURCE and _FILE_OFFSET_BITS=64 profiles distinguish
the additional names from ordinary 64-bit offset selection. Linux absent
profiles must fail through Clang and publish no executable. Darwin omits these
Linux declarations and requires exact missing-member source diagnostics.
