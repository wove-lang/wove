<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Completed value-if branch types

Issue #2255 explains the exact failed equality between two completed closed
builtin arm types. Source24 and the original else operand remain the primary,
including when reversing the arms makes that operand a literal. The payload
uses the existing two keys but JSON exposes only then_type and else_type.
No enclosing declared expectation, binding, declaration or repair is inferred.

The existing left-arm value/ownership guard stays first. Equal-type ownership
failures, nominal/native/owning keys and earlier predicate, shape, target, arity
or argument failures retain their paths. Matching inferred arms remain accepted.
The full value_if graph suite protects selected-arm evaluation and ownership.
Nested and receiver completion cases exercise the existing semantic-error
transport without a call-specific bridge or resolver search.

The control packet unit checks owned snapshots, exact JSON/human then/else
fields, stale evidence omission, malformed/namespace contexts and exact/short
JSON capacities. The original condition join CLI and graph consumers are
adopted explicitly. Completed #2250 inferred-arm controls need deliberate
composition only for its true inferred mismatches; its matching/arity controls
and earlier fixed-return reason34 remain separate.
