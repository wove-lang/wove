<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Entry and library contracts

Run `make test-native-entries test-native-library-cases` with the final compiler.
Make also builds the shared prepared-facts projection and supplies its path as
the optional third argument to `library/check.py`.

The entry and environment recipes check compiler-selected entry points and
complete public export sets through retained preparation facts. Generated C
and public headers are opaque artifacts: existence, publication preservation
and complete byte-prefix checks remain separate from language semantics.

Typed C/C++ consumers check the exact public ABI and use native declaration
clashes to reject known private or unrelated header members. Existing native
complete-symbol lists, loader identities, runtime results, frontend argv
counts and failure/publication contracts remain in their original recipes.
Checked arithmetic is observed from the original checked integer opcodes.
