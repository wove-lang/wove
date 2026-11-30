<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The shared header runner installs the compiler outside the checkout and
tests both the bundled `<wordexp.h>` and equivalent project provider.
The callable binding has two Wove arguments; its native third argument is
fixed to `WRDE_DOOFFS`. `native:alloc WordExpansion` initializes zero offset,
and its optional offset reserves leading native slots without returning
them as words. The native shell expansion semantics remain unchanged.

`probe.wove` executes real libc expansion and compares its exact words with
independent direct C calls. It covers quoted and escaped words, empty input,
an empty word, nonzero offsets, native bad-character/syntax errors, ordinary
scope cleanup and explicit consumption. Every loaded row retains the
original native string address and length under its owner's loan.

`mirror.wove` uses the test-only native ABI mirror in `oracle.h`. Its named
input cases produce complete, partial, empty and inactive outcomes. It can
fail each allocation of that mirror, counts all outstanding allocations,
calls and drops, and sets a known errno. The Wove assertions verify exactly
one cleanup for complete and partial results, no destructor for other
errors, retry after an inactive failure, moves, consuming cleanup and
C-string scratch errno preservation. This mirror does not interpose on
libc or claim to force real libc allocation failure.

The profile manifest stores exact ownership/arity diagnostics and trapping
pre-call controls. An exit observer proves that reinitializing an active
owner never enters the producer again, and consuming/viewing an inactive
owner never enters the destructor. ASan/UBSan cover both real native calls
and the complete mirror lifecycle. Deliberately trapping cases run without
sanitizers because process exit does not unwind Wove resource scopes.

`WRDE_NOSYS` expectations follow the audited native profiles: Darwin exposes
it in all four, while glibc exposes it with X/Open/GNU settings. It can be an
enum, so it uses the ordinary native integer-constant binding. A synthetic
project-header enum verifies that this path accepts enum values. Hidden
glibc profiles use the existing native-error field manifest and preserve
Clang's undeclared-identifier diagnostic. Separate optional-constant fixtures
use the same bundled/project headers and profiles: visible macros and enums
match the native oracle, and hidden selections retain E76 and the exact
selector span. The ordinary provider binding keeps its native-error behavior.

Run `make test-native-wordexp`. The shared matrix covers C11, C17 and C23
under ISO, POSIX, X/Open and extension profiles. No header-specific runner
or product native wrapper is involved.
