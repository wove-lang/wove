<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Concrete callable storage

The installed final compiler builds successful runtime cases with O3, strict native
warnings, AddressSanitizer and UndefinedBehaviorSanitizer. They exercise struct
fields, fixed and heap arrays; replacement and independent copies; shared and
mutable views; returned function values and owning arrays; iteration and bulk
copy; heap/fixed exchanges returning the previous callable; exact generic storage; imported aliases; and inline wide/void signatures.
An indexed target records evaluation before its argument and exactly once.
Heap arrays and existing typed views lend shared/mutable subranges; a separate
runtime bounds case preserves the exact range trap.
Equivalent bundled and project bridges are called through ordinary Wove wrapper
functions stored in all three forms.

Negative cases preserve exact parameter, result and arity matching, distinct
generic arguments, complete field initialization, shared-view permissions,
named loans and moved-owner diagnostics. All successful indirect calls use
initialized matching function references.

`tests/stage-2/generics/callable_keys.wove` uses the ordinary checked Wove graph.
It checks that generic and fixed-array fingerprints survive callable table-row
permutation. It then forces two retained signature fingerprints to collide and
requires exact argument comparison and lookup to keep both generic instances.
Run it with `make test-stage-2-callable-storage-keys`.

Callable options use the same explicit-presence value representation as ordinary
record options. The optional cases check inferred function-reference signatures,
exact equivalent aliases, one evaluation of a returned option, independent copies
and replacement, imported and inline payloads, and fixed/owned aggregate storage
through returned owning records. They retain exact signature mismatch and
moved-owner diagnostics, plus the authored span for an absent unwrap.
