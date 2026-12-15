<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native large-file status

One Wove body exercises ordinary `stat`, `fstat`, `lstat`, `fstatat` and their
explicit Linux `64` counterparts through bundled and equivalent project bridges.
The selected record always comes directly from the canonical sys/stat provider.
Both normal and early exits close both descriptors and remove the private paths.

The fixture exclusively creates its directory, a three-byte sparse file extending
past 32-bit file sizes, and a relative symbolic link. Named native oracle calls
receive the same path, descriptor and flags as each Wove call. Successful output
compares the ten exposed native fields individually, without assuming padding,
layout or internal members. Failed calls compare only raw status and errno;
failed output is never read. Relative directory lookup, following and no-follow
flags, invalid descriptors, invalid flags and missing paths are distinct checks.

Availability helpers require the actual functions and setup prerequisites without
enabling feature definitions. Independent address/record probes cover every
C11/C17/C23 profile even where a combined execution prerequisite is absent.
Darwin selection failures retain the requested name, reason and authored span.
