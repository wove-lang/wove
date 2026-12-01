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
checked in both check-only and bin modes. Check-only mode trusts the authored
native operands and preserves the complete output tree. Bin forwards each real
Clang diagnostic, preserves the existing executable, and retains the newly
emitted C for diagnostics. No native operand or signature verification runs.

Across C11/C17/C23 and ISO, POSIX, X/Open, GNU, default and ANSI profiles,
the runner groups each origin's applicable public-member assertions by
native context. Darwin text cases compare ERA/ALT_DIGITS and both `_l`
forms with direct C, preserve a present empty result when returned, and
check owned results after releasing the explicit C Locale. They compare
the native result rather than hardcoding the audited implementation's
empty contents. `text-darwin` inventory rows remain deferred on GNU:
its public result supplies no sufficient packed count/readability contract.
Linux-only selection failures assert that all four aliases stay unavailable
for both provider origins in every standard.
Locale-data-dependent branches remain subject to the prerequisites above.
