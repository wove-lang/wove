<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Boolean operand type diagnostics

[#1725](https://github.com/wove-lang/wove/issues/1725) explains existing
non-Boolean operands of `bool:not`, `bool:and` and `bool:or`. Source 24 and the
original bad operand byte span stay unchanged. The existing
`operator.operand_type_mismatch` reason carries expected `bool`, the closed
actual scalar type and a one-based operand index. A captured internal operator
identity selects the canonical operator name and the shared guidance:
“Supply a Boolean expression for this operand.” JSON and human output consume
the same owned packet; neither reads source text to infer the operator.

The existing projector requires a completed parent operator with its original
result, operand and unary/binary arity contract. The exact pending operand and
retained type proof must agree. Eligible ordinary direct-call results use the
same bounded parent reader. The original source-order checks and earlier name,
move, borrow, result, arity, malformed-form and unsupported-type failures keep
precedence. Native, indirect, owning, nominal and unproven call-result contracts
retain their existing paths. No Boolean admission or short-circuit code changes.

The 39 programs contain 20 explained mismatches and 19 controls. They cover all
three operators, both binary operand positions, dead right operands, eligible
receiver spelling, literals and bindings, nested operators, ordinary calls,
imports, generic bodies, attached metadata and UTF-8 bytes with physical CRLF.
The controls retain unrelated integer/shift, branch-condition, unsupported
owner/record/callable and native-result diagnostics. Two accepted programs
return 42; the side-effect counter observes exactly the two evaluated right
operands of the four true/false conjunction/disjunction combinations.

The native CLI manifest supplies 91 cases: paired JSON/human checks, default
JSON, ten production cc/bin failures preserving previous artifacts, and two
accepted native executions. The accepted cases use strict warnings, ASan and
UBSan. Thirty-six supplied graphs pin the original primary, retained reason and
absent binding/declaration evidence. The existing operator packet unit adds
Boolean identities, invalid/stale contexts, source namespace and warning
controls, owned text, and exact/short/zero output capacities.

An audit of 424 existing generic Source 24 native-CLI JSON expectations found
nine fixtures containing Boolean selectors. Eight retain their diagnostics;
the `bool-operator` call-result JSON/human pair and graph now explain the same
operand at bytes `270..281`. The 912 generic Source 24 header/profile records
contain no Boolean selectors. Recursive inspection of 299 valid JSON/JSONC
manifests found no further generic Source 24 structured objects. The audit
uses authored Wove fixtures and diagnostic namespaces, without parsing C or
regenerating expectations.

Validation uses the normal final compiler, all 21 shared diagnostic units,
425 existing diagnostic graphs and the existing diagnostic native CLI
manifests. Independent baseline observations retain the same Source 24 spans.
Both accepted programs also emit opaque C bytes identical to the retained
baseline and execute with the same status under strict sanitizers.
