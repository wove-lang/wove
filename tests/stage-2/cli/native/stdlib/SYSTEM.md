<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native command processor

Both provider origins call `system` under C11, C17 and C23 in all four feature
profiles, with plain and O3 ASan/UBSan recipes. Null availability queries
compare zero/nonzero availability with an independent volatile C call. A host
without a command processor ends there. Otherwise empty text and the fixed
commands `exit 0`, `exit 7` and `exit 127` compare the original raw statuses.
The fixture does not assume a wait-status encoding. It supplies no external
or user-provided commands, files, network access, sleeps or timing conditions.

A separate fixed-array NUL run checks the original input span before native
execution, with no live heap owners. Native command interpretation and process
and signal effects remain libc's contract. This public binding adds no command
processor use to the compiler's implementation.
