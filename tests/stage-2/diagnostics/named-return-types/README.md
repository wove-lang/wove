<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Named value-return diagnostics

Issue #2801 extends existing reason34, `return.type_mismatch`, to an ordinary
atom at the original explicit return root. The failed parameter/local read
already retains unequal semantic identities. The actual checked function result
confirms the expectation; canonical nongeneric Wove struct/enum declarations
supply names through the same tagged, independently owned type-text transport
as named arguments. Builtin/nominal mixed pairs use that transport too.

This changes only explanation. Source24, exact primary spans, nominal identity
and first-error order stay intact. The optional note points to this function's
actual authored result operand, including an imported alias spelling. Rendering
never resolves that alias or consults the type table. Calls, constructors,
specializations, native/scoped aliases and borrowed-return-origin contracts
retain their separate paths. Homonymous names and incomplete display evidence
keep the generic error rather than describe equal text as different types.

The 32 CLI rows pin exact JSON/human output for struct parameters and locals,
payload and plain enums, mixed builtin/nominal pairs, multiple returns and
imported canonical aliases. Imported annotation and canonical-name files retain
physical CRLF; the canonical filename contains UTF-8 and quotes. Constructor,
unresolved-name and moved-value controls retain their original explanations.
Two formatted valid neighbors compute 42 through the returned struct field or
enum payload under strict warnings and address/undefined sanitizers. Two
formatter rows pin its existing complete-facts fallback and preserve its input.
Eight graph cases protect exact return-root and annotation coordinates.

The existing return packet unit owns an additional named-return helper covering
unavailable, malformed, borrowed, specialized and foreign authority; released
or overwritten checker/name/packet-source storage; independent captured-reason
validation; missing primary excerpts; and exact/short JSON output capacities.
The existing named-argument helper still runs through its owning argument unit.

Before evidence uses actual green master 691688e1d and the genuinely built
1bd1e38 release with the identical full source tree. After evidence uses the
normal self-hosted release from 2df28febb, literal
`wovec 0.0.261210.1418-2df28fe`, SHA256
`92ab3a7feed57b334e180a8585ff852f848f55180f59cd796f0d8419d9948259`.
Artifacts and immutable delivery evidence live under
`build/named-return-type-diagnostics/`.

All 638 original complete contracts across eight owning CLI suites pass:
624 public streams are byte-identical and 14 formatter cases differ only in
actual per-run absolute workspace paths. Their full stock expectations remain
unchanged. All 168 graph contracts and fresh return/argument units pass. The
Wove-only expectation inventory separately finds the existing `escape-handle`
and `return-escape` primaries; both complete native/borrow contracts pass with
before and after compilers. No existing expectation is regenerated.
