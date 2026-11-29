<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

`items.tsv` is the audited public-member checklist. Positive fixtures group
all applicable assertions in one program for each standard/profile/origin.
The C oracle uses the selected native constants and original query calls.
Text and one-char results have separate checks. Localized bundled fixtures
use Darwin's xlocale header; project fixtures use the explicitly inclusive
user header.

The scope fixtures keep a process-wide mutex across each query and copy,
exercise both current-locale and independent-Locale currency data, and
check earlier snapshots after later native queries. Darwin fixtures require
two installed locales with different nonempty currency strings, so its
shared scratch path is exercised. Hosts without those locale data files
still exercise C-locale results; that does not count as localized scratch
execution on those hosts. Scope-exit copies are checked after their Locale
owner is dropped.

`negative/cases.tsv` groups all hidden GNU operands in one C compilation and
checks each diagnostic individually with the native error limit disabled.
A second group checks hidden legacy/Darwin operands under strict POSIX.
Across both origins and all three standards this is twelve contexts, each
checked in both check-only and bin modes. Both commands forward the native
diagnostics and preserve existing C and executable artifacts. Fixed-operand
validation is batched by the shared compiler path introduced in #1111.

Across C11/C17/C23 and ISO, POSIX, X/Open, GNU, default and ANSI profiles,
the Darwin runner schedules 180 positive builds and 18 check failures; the
glibc runner schedules 108 positive builds and 30 check failures. Each also
runs the twelve native rejection groups in each command and eighteen
cached macro queries. These are grouped compiler invocations, with every
applicable public member asserted inside its group. Locale-data-dependent
branches remain subject to the host prerequisites described above.
