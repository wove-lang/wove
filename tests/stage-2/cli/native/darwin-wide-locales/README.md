<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Darwin explicit-locale wide operations

Exercise the original `wcwidth_l`, `wcswidth_l` and six extended wide
classification names through both bundled and user bridges. Compare full signed
native widths and exact classification masks in the same actual LC_CTYPE locale.
C is mandatory; Unicode controls run when an explicit en_US.UTF-8 locale exists.
No global locale is substituted. Include valid control/printable characters,
NUL, WEOF for classifiers, and valid Unicode width/classification examples.

Counted widths use original copied/relayed `ConstWCharCursor` values. Cover
nonterminated exact prefixes, valid backed zero-count views, early NUL with a
count beyond the view and full native SIZE_MAX, and native nonprinting failure.
Observe original pointer identity and complete source preservation. Mutation and
transfer after the helper returns protect call-scoped leases while existing
cursors retain their original lenders.

The stock runner retains C11/C17/C23 and all four standard/feature shards.
Native declaration probes, rather than substitutes, establish host availability.
