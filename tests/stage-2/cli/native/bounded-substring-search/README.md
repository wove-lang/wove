<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original bounded substring search

Canonical and project declarations preserve raw ConstCharCursor input, an
original terminated needle, full native Size and an original CharCursor result
with input lenders. There is no interior-result or return-extent annotation.
Six present Darwin contexts run under O3 ASan/UBSan; six restrictive contexts
retain Clang missing-declaration/Driver68 and absent executable controls.

An independent native call compares original pointer identity and errno for
nonterminated exact heap input, exact bounds, cut-off matches, no match, zero
count, empty needle, an early NUL with a larger count, a native count above 32 bits,
bytes after NUL and a match beyond the cursor's narrow Wove view. The needle may
be mutated and moved after the call. Focused causes retain input lenders, local
escape rejection, original raw input/count types, caller arity and the absence
of a new position grant. Each result must alias the caller-owned original heap storage.
