<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Explicit-locale calendar formatting

Use the real five-argument `wcsftime_l` and `strftime_l` APIs with canonical
wide/plain characters, native Size, original Calendar and live Locale.
Separate bundled wide/byte header variants keep Linux wchar.h and time.h
ownership intact. Darwin uses xlocale.h. Its project bridge rejects null
locales for both functions where the bundled declarations allow them.

Native reference formatting derives zero, insufficient, exact-fit and larger
capacities from fixture-owned storage. Backed zero-capacity output remains a
valid original pointer. Compare the full native result and errno, original
calendar fields and locale identity, outside-capacity canaries, and only the
defined nonempty terminated output prefix. Read no permitted output on zero,
including a valid empty-format result. Calls release their leases before
ordinary output/format/calendar mutation and Locale transfer and cleanup.

The mandatory native C locale covers numeric, named and locale-selected formats.
An independently acquired French LC_TIME locale runs when installed; failed
optional acquisition supplies no replacement locale. Global locale is unchanged.
Run each feature profile in C17. Linux wide formatting uses its GNU declaration.
Byte formatting uses POSIX, X/Open and extension profiles on Linux.
