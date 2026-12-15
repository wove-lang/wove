<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native rename extensions

Actual original rename/renameat controls and optional Linux renameat2 or Darwin
renamex_np/renameatx_np calls retain both paths, independent directory descriptors
and unsigned flags. Both bridge origins and all standards/feature profiles use
the stock header runner, including strict native absence failures.

Each native reference and Wove call owns separate binary source/destination files
under one exclusively created fixture root in the staged build directory. Zero
flags must perform replacement, no-replace flags must return native EEXIST and
preserve both contents, and no-replace with an absent destination must succeed.
Full-width invalid flags preserve raw status/errno and the resulting complete
file states. Relative APIs receive distinct source and destination directory
descriptors; pathname APIs use explicit caller strings. No inherited file path
is renamed or removed. The context owner cleans only its acquired descriptors
and created names on normal and early returns; cleanup is observed before reuse.

Flags are the original public header constants. Exchange/whiteout and other
filesystem-specific modes remain native operations; this suite executes only
regular-file replacement, no-replace and invalid-flag cases.

Each of the eight public flag constants also has an individually availability-gated
Wove u32 consumer through both origins, compared with an actual native reference
value. These checks do no filesystem work and cannot be skipped merely because
another flag is unavailable in that SDK or feature profile.
