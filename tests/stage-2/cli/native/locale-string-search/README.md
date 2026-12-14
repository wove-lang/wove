<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original locale-aware string search

Both providers call actual strcasestr_l with all three native operands under
C11/C17/C23 and four Darwin feature profiles, O3 ASan/UBSan. The independent
native oracle checks the original pointer, absence, exact original-view offset
and errno. Cases retain first match, empty needle, absent match, empty input,
overlapping views, input aliasing and bytes after NUL. NULL selects C under a
French Latin-1 ambient locale when available, with UTF-8 fallback. Latin-1
uppercase/lowercase bytes distinguish NULL/C from ambient rules. Separate
supplied French owners retain native behavior when installed. Returned pointers alias original checked storage; each terminator is caller
supplied.

The cursor outlives a locally acquired locale's automatic cleanup; the needle
can be mutated and moved while that result remains usable. Input storage still
lends its readonly window. Isolated imports avoid the oracle's incidental native
headers. Focused diagnostics retain caller arity, owner/type requirements and
original input lenders through bundled and equivalent project declarations.
Linux availability remains native selected; no Linux locale-search binding is
introduced by the Darwin-only provider.
