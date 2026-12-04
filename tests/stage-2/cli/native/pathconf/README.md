<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Path configuration selectors

The fixture exercises the eleven added `_PC_*` selectors and the existing
`_PC_NAME_MAX` control through both the bundled `<unistd.h>` provider and an
equivalent project bridge. Each selector is compared with its C expression.
Both `pathconf` and `fpathconf` then compare their exact native `long` result
and saved `errno` with independent C calls, including indeterminate limits,
an invalid selector and an invalid descriptor.

The fixture opens one real directory descriptor. Every completed query path
closes it through the public Wove bridge, and native `fcntl` verifies `EBADF`
afterward. Failed setup closes its descriptor before returning. The existing
header runner relocates the compiler and runs both provider origins under
C17 POSIX.1-2008 with address and undefined behavior sanitizers on Darwin and
Linux. This profile covers the same declarations inventoried by Clang across
C11/C17/C23 and ISO/POSIX/X/Open/extension contexts.

The inspected macOS 27.2 and glibc 2.41 headers expose all eleven additions on
Darwin arm64 and Linux aarch64/x86-64. The POSIX.1-2024 names `_PC_FALLOC`,
`_PC_TEXTDOMAIN_MAX` and `_PC_TIMESTAMP_RESOLUTION` are absent from those
headers and remain explicitly omitted in the provider. The fixture has no
header parser, substituted selector numbers or generated-C size/count oracle.
