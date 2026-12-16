<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native large-file status

One Wove body exercises ordinary `stat`, `fstat`, `lstat`, `fstatat` and their
explicit Linux `64` counterparts through the bundled bridge.
The selected record always comes directly from the canonical sys/stat provider.
Both normal and early exits close both descriptors and remove the private paths.

The fixture exclusively creates its directory, a three-byte sparse file extending
past 32-bit file sizes, and a relative symbolic link. Named native oracle calls
receive the same path, descriptor and flags as each Wove call. Successful output
compares the ten exposed native fields individually, without assuming padding,
layout or internal members. Failed calls compare only raw status and errno;
failed output is never read. Relative directory lookup, following and no-follow
flags, invalid descriptors, invalid flags and missing paths are distinct checks.

A separate C17 extensions case uses the same private file, link and cleanup.
On Darwin, `chflags` follows the link and `fchflags` restores the target's
original flags. `lchflags` and `lchmod` then change only the link. On Linux,
`lchmod` changes the regular file's mode and `futimesat` sets distinct access
and modification times relative to the directory descriptor. A second call
selects the file descriptor directly and requests the current time.

Clang checks the prerequisites for ordinary and explicit 64-bit calls
independently under C17 with extensions. Darwin selection failures retain
the requested name, reason and authored span.

On Linux, setting only the default offset width leaves the canonical record's
blksize_t prerequisite hidden (Header72). X/Open reaches each missing native
function (Driver68). Both cases retain their exact diagnostic packets.

The extended-attribute case uses the same private file, open descriptor and
symbolic link. It creates an empty attribute, replaces it with binary data,
distinguishes link and target, and checks a complete NUL-delimited name
without assuming list order or excluding unrelated filesystem attributes.
Darwin passes position and options explicitly and can query with a null output
at nonzero capacity. Linux uses size zero for queries and separate no-follow
calls. The existing cleanup removes the private entries on every path.
