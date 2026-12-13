<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Named-local scalar field addresses

The original four-operand `mbrtowc` reducer writes a native WChar field of an
ordinary named-local Wove Guard before evaluating its separate original-backing
ConstCharCursor input. A plain scalar control preserves the original passing
case. The constructor uses the existing shared-view formal over original fixed
storage; no source copy, native wrapper or hidden operand is introduced.

A nested ordinary field retains all surrounding guards. The independent sibling
case passes two original fields and a later cursor to an actual native function,
then checks both writes and the untouched sibling. These strict C17/O3 native
programs retain ASan/UBSan and one compiler child per case.

Focused negative controls keep the exact authored same-field and whole-record
overlaps, an equal-C-representation nominal mismatch and readonly storage
refusal. Existing provenance-complete unit controls retain unavailable and
mismatched current storage boundaries. Native layouts, indexed places, pointer
hops and borrowed-formal projections keep their existing independent owners.
