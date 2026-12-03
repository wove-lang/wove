<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Private native constants

The count provider owns FIXTURE_COUNT. A second user-authored bridge selects it
explicitly or under a private alias, then uses that original declaration as a
native byte-array extent. The consuming header requires the count header first,
and C observes the actual array length and last byte written by Wove. The tests
never interpret C source or substitute a guessed integer for the native expression.

Same-provider and entry-module imports provide controls. Other cases cover native
integer aliases, a count whose own type is imported, an unrelated same-named
constant, and type/value aliases sharing one local spelling. The bundled parity
case imports actual Termios Cc/NCCS into a user control-character buffer, without
assuming their selected native size or count. Strict C11/C17/C23 and optimized
sanitizer runs execute these programs.

Exact negative diagnostics cover missing or wrong-namespace selections, duplicate
canonical declarations, private names crossing bridge/export boundaries, inactive
constants, unsupported globals and a malformed unused constant. A dependency cycle
and a failed private selection followed by an independent bad function cover graph
recovery. Inactive uses leave missing selectors unexamined. Source failures preserve
the entire previous publication snapshot; Clang failures preserve the previous
executable while retaining C according to the existing native failure contract.
