<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Readonly native record globals

The existing native CLI runner checks distinct source failures and actual Clang
incompleteness. Its existing host recipe runner executes C11/C17/C23 strict
O3/ASan/UBSan programs linked to one ordinary native object fixture. Native
functions compare pointer identity with real external const globals; a copied
temporary cannot pass. Record values and opaque larger values retain exact
native ABI, helper forwarding and local copy behavior. A mutable local copy
changes without changing the original. A value-only import must register its
private, renamed canonical record dependency without a public type import.

The former `plain-native-record-values-record-global` rejection is deliberately
migrated from `../cases.tsv` to an observed positive in `native.jsonc`. It still
uses the original Pair declaration and foreign binding. Other original native
record value negatives are preserved.

Writable globals, integral constants, expression macros, direct writes, mutable
loans, retained loans, nominal mismatches, native owners, owner fields and borrowed
descriptor fields remain rejected at their authored spans. Incomplete native
records fail in Clang at actual value compilation; no header inspection or
completeness probe is added. No provider, wrapper or runtime getter constructs
these native objects.
