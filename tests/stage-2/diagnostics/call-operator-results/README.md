<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Ordinary call results at exact integer operand roots

Issue [#1704](https://github.com/wove-lang/wove/issues/1704) retains closed
builtin result facts at an existing ordinary Wove call rejection when the call
is the exact pending operand of a completed integer operator. Source 24 and the
whole-inner-call primary stay unchanged. The existing operator projector
publishes reason 35, `operator.operand_type_mismatch`, expected/actual types and
a one-based operand ordinal. JSON and human rendering share that structure;
there is no parameter, binding or declaration evidence, cast advice, new reason,
renderer, help field or schema.

The failure-only gate confirms the untouched pending seed, original call span,
immediate completed parent, selected ordinary plain Wove result and absence of
provenance. A shared constant-time parent-contract reader preserves the existing
integer arithmetic/comparison whitelist, concrete operand, result and unary or
binary arity checks. The existing projector alone walks siblings for membership
and ordinal. Return and ordinary-call argument proofs remain separate. There is
no second resolver/projector walk, renderer inference, ancestor search, new
operator support or accepted-language change.

Native, worker, indirect, entry, variadic, provenance-bearing, nominal, owning,
contextual and unproven targets keep their established paths. Specialized
target forms and float/bool/shift/rotate/bit-count/integer-check/type-operand
equality contexts remain excluded. Operator consumer-result, metadata and arity
validation, operand source order and earlier operand failures keep precedence.
An inner result mismatch still wins before its later missing/extra, unresolved
or moved arguments.

The independent parent is actual master `3ecca5ec`, whose compiler, runtime,
provider and project inputs equal the retained functional producer
`0.0.261203.0233-6c58416`. The original audit also reproduced the exact failure
with the compatible normal final `0.0.261203.0233-f90f9ba`; its only production
source differences are independent inspection navigation modules. The candidate
normal final is `0.0.261203.0311-c3476c7`, built from the clean support source.
Its three generated C products are identical, and normal self-host, smoke and
check-only gates pass. Parent, candidate, PR Zero and resulting-master CI retain
separate source and phase attribution.

Forty-seven independent parent/candidate programs contain eighteen adopted
mismatches and twenty-nine unchanged controls, including three accepted
programs. Coverage includes first/second/unary operands, comparisons with bool
results, checked arithmetic/division, unsigned expectations, bool/float actual
results, imports, attached metadata and UTF-8 bytes with physical CRLF. Two
accepted ordinary programs execute with status 42. A forbidden cfg directive
is a genuine unchanged Source 21 control; no selection error is removed.

The public manifest has 106 cases: paired JSON/human checks, ten production
cc/bin failures protecting old artifacts, and two accepted native executions.
Forty-four supplied graphs pin the same primary, reason and absent optional
binding/annotation evidence. Six existing public rows and two existing graphs adopt
this exact role: the #1698 operator-descendant pair, #1685 operator-child pair
and original operator call-result-control pair; that original pair also gains
a supplied graph. Existing argument, return and
operator packet units preserve their prepared-text and bounded-output contracts.

A schema-qualified source audit inspects 398 generic Source24 native-CLI JSON
records and 900 header/profile records before these adoptions. Wove token
ancestry selects exactly the three adopted native-CLI JSON cases as whole-call
primaries directly inside a width-prefixed integer form; no profile case has
that shape. Only those focused old expectations are executed. The audit uses no
C-source parsing, native compatibility reconstruction, broad profile execution
or blanket expectation regeneration.

Boolean `not`, `and` and `or` operand roots now use the same bounded call-result
proof under [#1725](https://github.com/wove-lang/wove/issues/1725). The original
`bool-operator` JSON/human pair and supplied graph adopt the named Boolean
operand explanation and guidance; their Source 24 primary remains `270..281`.
The other exclusions above still apply.


Issue [#2781](https://github.com/wove-lang/wove/issues/2781) subsequently adds the
existing checked floating family to this same parent reader and owned type
transport. The dedicated floating suite retains the former float fallback
primary while adopting reason35; all other exclusions and precedence controls
remain unchanged.
