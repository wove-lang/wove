<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Darwin null locale convenience calls

All 73 supported synchronous convenience functions receive literal `null` and
an independently acquired C locale through both bundled and equivalent project
providers. Each pair preserves the complete native result and errno. Parsers
also compare actual original stopping pointers; transforms and calendar calls
compare complete caller buffers, including untouched capacity. The native helper
selects a French global locale when installed, so NULL/C must remain independent
of ambient numeric, case, collation and calendar rules. C11, C17 and C23 run in
all four feature profiles under O3 ASan/UBSan.

Separate narrow-string fixtures import only the tested header, without the
oracle or incidental native headers, in both project/import orders. These protect
the public string.h/strings.h dependencies required by xlocale.

The existing family groups retain present-owner, moved-owner, source lender,
output policy, type, count and input-preservation cases. Their stricter authored
project declarations may still reject NULL; Linux declarations also remain
present-only. Only obsolete bundled Darwin NULL rejection rows are replaced.
Descriptor source provenance and variadic monetary-prefix support remain
separate gaps in `stage-2/llvm-libc/GAPS.md` and issue #318.
