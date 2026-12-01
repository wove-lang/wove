<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These standalone installed-compiler fixtures exercise the
[counted packed-string contract](../../../../../stage-2/c/packed-snapshots.md).
They preserve empty rows, raw bytes, order and independent ownership;
distinguish null from present count-zero; and check numeric dimensions
before native entry. Native aliases, 128-bit values, literal/count-only
forms and ordinary macros use the same adapter. Source contracts reject
unsupported dimensions and result shapes. Owner controls exercise copies
after release, moved owners and later consumption of a live loan.

Guarded pages immediately follow the Nth terminator, including when the
bound is larger than the readable prefix. Count-zero snapshots use an
unreadable pointer. Missing terminators inside a bound trap without reading
the following byte. Selected cases run under ASan/UBSan. Check-only mode trusts native pointer
declarations. Actual Clang failures preserve the previous executable and
unrelated C, while ordinary builds retain their new diagnostic C. Wove
failures preserve the whole prior output tree.

The allocation probe shares its interceptor with native byte snapshots in
`tests/support/snapshot/`. It rejects each of eight table/row descriptor or
backing allocations and verifies that no owned prefix remains at exit.
Additional outcomes cover count-zero table allocation, missing termination
before allocation, native null, unreadable count-zero backing, and native
errno restoration after the allocator changes errno. Assertions remain in
Wove and the case manifest; C supplies the allocation fault and cleanup
observer.

Recorder cases compare 24 packed getters with ordinary text snapshots and
mix macros with an ordinary function in C11/C17/C23. The shared external
call contract checks the exact target command and one complete native C
invocation for bin. No declaration, prototype or snapshot verifier runs.
Runtime, allocation, trap, ownership and output-preservation checks remain
independent of this tool contract.

Run `make test-native/packed-snapshot/cases.tsv test-native-packed-snapshot-failures`.
The full C Interop target includes both fixture groups and the original
byte allocation controls.
