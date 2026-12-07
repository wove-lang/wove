<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Proven struct field stored-value types

Issue [#1610](https://github.com/wove-lang/wove/issues/1610) explains only an
existing exact closed builtin mismatch at the written RHS root after an
ordinary Wove field place has passed its existing checks. Reason 38,
`struct_field_store_value_type_mismatch`, publishes
`struct.field_store_value_type_mismatch`. Source 24 and the authored RHS
span stay unchanged. The actual forms are `(set (struct:get p value) rhs)`
and `(set p/value rhs)`; `struct:set` remains a syntax control.

The target is already a checked kind-52 field projection with its exact type
and ordinary storage root. `plan_statement` retains that expectation and
`plan_value` copies the seeded RHS type before expression checking. The
assignment statement is still pending: emitted kind 97 is a local until the
value succeeds. The failed-path helper confirms normalized operands, target,
RHS root/span, copied seed and existing mismatch. It never assumes a completed
assignment row, repeats field lookup or performs a second type check.

Use the existing two-type facts with index zero and no parameter identity.
Both output formats share the owned message without an ordinal, invented
field name/declaration or cast advice. Plain scalar-reference assignments have no checked field projection and
retain their diagnostics. Ordinary writable locals now use the separate
[#1753](https://github.com/wove-lang/wove/issues/1753) assignment proof; the
local-assignment control pair and graph adopt its reason without field context.
Earlier return/argument/operator/index/array-store contexts and target arity,
lookup, receiver, immutable, move and loan failures retain precedence. Native
records, native/nominal identities, constructors, owner replacement and
unsupported partial moves are excluded. Unproven operator/call results stay
generic. A checked scalar field in an otherwise owning Wove container uses
its existing admission and loan rules.

The frozen parent observations retain actual master `ec335d96` and real
normal producer `0.0.261202.1223-d1fb90a`. Four malformed initial declaration
probes are explicitly excluded from the adopted evidence; corrected native
aliases, enum identities and mutable scalar pointees have separate controls.
Twenty-nine usable programs and thirteen additional origins/controls give
42 programs / 84 paired JSON-human views. They cover canonical/path forms,
literal/local/formal/pointee and nested/generic fields, reverse integer,
float/bool/byte/wide types, typed bounds, an owning container, imported bodies
and physical UTF-8/CRLF origins. The inherited seed-only field-append change
has no installed Stage 2 implementation/provider difference from that parent.
The candidate receives its own normal producer and true source/version.

The public manifest has 104 cases: 84 paired views, fourteen production cc/bin
failures protecting previous targets and retained C, and six admitted native
programs returning 42. Twenty-seven graph cases independently pin reasons,
original spans and evidence, including the existing unknown-field declaration.
The shared final-compiler packet unit covers eighteen valid, malformed and
unrelated contexts, copied UTF-8/escaped paths and source ownership, absent
excerpts, rejected ordinals/parameter identities, unknown/equal keys and
exact/short output and stack capacities. Existing array-store, index and
return packets retain their distinct reasons.

The independent native CLI consumer audit executes all 390 surviving generic
Source 24 rows unchanged. External/profile consumers use their own schema:
retained Wove-token inventories cover 848 records. The four termios native
field writes fail at the native receiver before the RHS, so none supplies
this ordinary field-place proof. Other profile records retain their call,
return, borrow, native-array or binding causes. Formatter code 13 belongs to
its parsing namespace. No blanket expectation regeneration, foreign-source
parsing or native representation inference is used.

Selected ordinary and already-supported callable results now reuse the same
closed write-value mismatch at the original whole-call span. Both supported
spellings share the existing checked lvalue contract and copied value seed,
including both deferred inline routes. No caller/sibling expectation or
invented binding/field declaration supplies the proof.

The existing call-result paired views and graph deliberately adopt this reason.
New exact cases cover selected targets and spellings, result-before-argument
order, matching calls, and retained index/field/immutable/move/arity/nested
causes. Fixed/nested places are covered. Array replacement and nested value-if
roots retain their original fallback; unsupported struct:set stays excluded.
The existing local-assignment44 helpers, projectors, renderers, transport,
ownership/provenance and successful-path contracts remain unchanged.
