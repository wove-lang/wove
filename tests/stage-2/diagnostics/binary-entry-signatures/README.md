<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Binary entry signatures

Reason 66 (`entry.signature_mismatch`) explains the existing binary `main`
contract: exactly one `&[]&[]u8` parameter and an `i32` result. Source 23 and
its original primary byte interval remain unchanged. Completed parameter guards
retain the known count; result checking retains an already resolved incompatible
result before the old reader discards it. Presentation copies only the original
incompatible primary, or uses an available closed type name when source text is
unavailable. It never reconstructs a full signature or resolves a type again.

The 25 CLI rows cover seven mismatches in JSON and human output: missing and
extra parameters, the old span signature, a scalar parameter, a wrong scalar
result, a nominal result, and result rejection before later parameter/body
errors. Four earlier failures retain mutable-argument-vector, unknown-result,
missing-body and duplicate-parameter diagnostics. Accepted controls cover a
normal binary entry returning 42, a configured library without main, and a
library's ordinary function named main. Existing test-root and imported-library
controls retain their modes and original expectations.

Seven packet controls cover owned text after source/path buffers are overwritten
and released, stale facts on a count mismatch, wrong-code and warning fallback,
argv namespace rejection, unavailable source with a known result name, and a
missing-fact fallback. Exact JSON/human formatting and exact-fit versus one-byte
short JSON capacity protect the shared owned presentation. Only an explicit
completed entry witness on non-warning source-located Source 23 is accepted;
unrelated facts are cleared. Missing main and other signature failures keep
separate contracts. No entry policy, syntax, adapter or renderer lookup changes.
