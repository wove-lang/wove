<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native descriptor offsets

The explicit Linux large-file calls use the canonical `sys/types.h` Offset64.
The C17 large-file64 profile exercises the positioned operations. Ordinary
controls retain unistd Offset. The default-offset64 profile checks that
selecting a wide ordinary offset does not expose the explicit names.

The bundled fixtures compare the actual positioned read/write, seek and
descriptor/path truncation against independent native calls. The fixtures
retain raw counts, full native offsets, errno, output bytes, cursor position
and bounded file content. They exercise a short read at EOF, zero transfers,
negative offsets and lengths, invalid descriptors and a missing private path.
They do not force a nondeterministic short write.

Seeking beyond 32 bits must leave both files four bytes long. A one-byte positioned write and short read use that sparse offset. Descriptor
truncation retains the full native length, followed by path truncation to two
bytes; no large write or allocation is performed. All names are below a directory
this fixture created exclusively, and normal and early paths close acquired
descriptors and remove only its own names. Raw descriptor cleanup is explicit
fixture ownership, not a new Wove descriptor owner contract.
