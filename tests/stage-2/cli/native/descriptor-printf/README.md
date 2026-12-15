<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Descriptor formatted output

The original optional dprintf uses the same raw-format/native-variadic contract
as fprintf, with the caller-supplied descriptor instead of a File. Both origins
compare actual native output bytes, per-call count and errno on independent
private temporary-file descriptors. No-tail percent escapes, native first-NUL
format termination, integer/float promotions, full unsigned values and an embedded NUL output byte are preserved.
An invalid descriptor must reach native EBADF without changing either private
output; the valid descriptor is reused afterward. The native call never owns
close responsibility, and both File owners close on normal and early paths.

The stock native variadic graph cases retain ordinary type/tail/arity rejection
controls. These tests never parse formats and supply matching native operands.
Actual declaration presence selects execution; absent profiles require native
compilation failure and no published executable.
