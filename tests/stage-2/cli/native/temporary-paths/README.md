<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original temporary-path contracts

The registered four-shard group runs actual `mkstemp`, `mkostemp`, `mkstemps`,
`mkostemps` and `mkdtemp` through bundled bridges.
Clang selects available declarations under C17 with extensions.
`mkstemp` uses stdlib; Darwin's other declarations use unistd, and Linux's
use stdlib. No renamed creators or fixed native operands are substituted.

One Linux extensions run shares the same guarded templates and cleanup checks
across `mkstemp64`, `mkstemps64`, `mkostemp64` and `mkostemps64`. It also
checks rejection of a negative suffix length on the combined call.

Each original mutable view starts inside an owned buffer, contains NUL and has
prefix, suffix and post-NUL guards. Native observers compare the original
storage, regular-file/directory kind and private permissions. Descriptor cases
close and unlink every successful resource, including unexpected successes.
Flag-bearing calls compare both explicit zero and `O_CLOEXEC | O_APPEND` with
actual descriptor state. Suffix calls preserve `.bin` and pass their explicit
native suffix length. Empty paths and negative suffix lengths check native
`-1`/null, `EINVAL` and unchanged input. An empty path is intentional: Darwin
can accept a nonempty template without any trailing `X` characters.

The directory case compares the exact returned pointer with the original
interior mutable view. A named and copied cursor preserves presence/null state;
the helper consumes its loan before the original owner is mutated again.
Separate focused refusals protect shared-input admission, mutation and movement
while a named result retains the owner. Unterminated original views trap at the
exact argument span before native entry.

The stock Make target places its ordinary runner staging under `BUILD_DIR`.
Every created path is relative to that private project directory; creators are
never given the observation snapshot. Successful files and directories are
removed before any outcome assertion, and the runner removes project staging.
No random name, generated C size or native module count is fixed by the tests.
