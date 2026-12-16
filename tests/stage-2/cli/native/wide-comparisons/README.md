<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Explicit-locale wide comparisons

Exercise the original `wcscasecmp_l`, `wcsncasecmp_l` and `wcscoll_l` calls
through bundled bridges in C17. Darwin includes `wchar.h` before `xlocale.h`.
Its project bridge rejects null locales for all three calls where the bundled
declarations permit them. Linux uses `wchar.h` under POSIX, X/Open and
extension profiles.

The fixture obtains an actual native C locale with `newlocale`, returning the
canonical `Locale` owner for ordinary `freelocale` cleanup. No production
acquisition API or global-locale replacement is declared. Compare complete signed
native results, errno and every input element with independent native calls in
that same locale. Returning the scalar and moving the original arrays and locale
after calls protects their call-scoped leases.

Unbounded comparisons include empty, unequal, case-equivalent and shared inputs
whose Wove views contain no terminator. Counted comparisons use original copied
and relayed const cursors, nonterminated exact prefixes, valid backed empty views
at zero count, early NUL with a larger count, full native `SIZE_MAX`, and shared
overlapping inputs. No source count bound, scan or replacement string is added.
Negative controls protect live nonnull locales, native count and element types,
and the original cursor's active loan during operand evaluation.
