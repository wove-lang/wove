<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The cases exercise ordinary and optional user declarations, equivalent project
and bundled locale getters, and both `cc --check` and `bin`. C11/C17/C23 use
the same checked-in native flags in both commands. Check-only mode trusts
native names and types. Actual Clang compilation diagnoses missing operands,
invalid casts and missing functions; unresolved native variables fail at link
time. Existing executable entries preserve identity, mode and bytes after
failure; ordinary native failures retain the emitted C for diagnostics.
Check-only runs preserve the complete prior output tree. The diagnostic-format case retains Clang's requested
MSVC location syntax and color output.

C-legal explicit pointer and null conversions compile and run the unchanged
Wove/native value assertions. Fixed operands, native pointer typedefs,
literal values, later operands, unused declarations and inactive declarations
keep their original fixtures. No native signature or availability audit runs.

The 24-getter recorder cases use the shared external call contract to check
the exact target command and one complete native C invocation for bin in
C11/C17/C23. The same contract covers ordinary and optional declarations;
all warning settings and runtime assertions remain enabled.
