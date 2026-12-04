<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Duplicate enum case diagnostics

Reason 59 explains only the ordinary enum match check that has already resolved
the subject's enum and selected variant and found that ordinal's seen bit set.
Source33 and the later authored pattern's byte span remain unchanged. Statement
and value matches preserve this explicit cause. Both renderers share the owned
categorical message `enum variant already has a case`; names, counts, previous
arm/declaration labels and extra resolution are absent.

The 51 paired programs cover both forms, first/later and payload variants,
fresh owning subjects, generic/imported origins, metadata and real UTF8/CRLF.
Fifteen cases gain the explanation, 28 rejecting controls stay exact, and eight
accepted cases retain their behavior. The controls preserve scrutinee and
ownership priority, malformed case/pattern/binder errors, variant lookup,
coverage-before-arm-result checks, and duplicate-before-unvisited-body checks.
A declared underscore is an ordinary variant. Missing coverage, integer cases,
enum/ordinary declaration duplicates and existing wildcard rules stay separate.
No match acceptance or exhaustiveness policy changes.

The native CLI manifest supplies 120 JSON/human, check/cc/bin, poisoned-output
and strict accepted-native rows. The graph manifest supplies 43 rejecting cases
with context capture. The packet unit checks 15 valid and malformed contexts,
including stale evidence removal, Source33/reason59 namespace pairing, warning
and argv fallback, owned snapshots and exact/short/zero bounded writers.
