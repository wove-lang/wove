<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native explicit-locale integer parsers

Preserve all original parser operands, native aliases, original terminated
input, nullable initialized output and writes-maybe lenders. Bundled calls compare
full signed/unsigned results, errno and original end pointers with direct native
calls under real C and available French locales. Cover no conversion, partial
conversion, base selection, values beyond 32 bits and native range failures.
No end-position authority is inferred from errno or the return value.

Copied end cursors retain both old and new lenders after the mutable slot dies;
a still-live end cursor permits transferring the locale owner. Focused failures
also protect canonical end/result/base types and reject unproven position access.

Run each feature profile in C17 and repeat Linux values in C23 for native
integer conversion semantics. The Darwin project bridge rejects null locales
where the bundled xlocale.h declaration permits them.

Unavailable native profiles compile an actual well-typed call through the shared
native-error path, requiring Clang to identify that exact missing function and
leave no executable. Source-only checking continues to trust bridge declarations.
