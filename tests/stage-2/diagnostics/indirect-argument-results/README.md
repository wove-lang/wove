<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Direct results at indirect argument roots

These cases retain the exact Source24 whole-inner-call primary while explaining
an ordinary direct result mismatch with the existing
`call.indirect_argument_type_mismatch` reason. The checked indirect parent has
already admitted its target, result and fixed arity. Only the original failed
argument root supplies proof; renderers reuse the existing error-only ordinal
walk and actual written outer target where available. Inline and stored targets
omit a binding label. Interned signatures supply no selected provider or formal.

The 21 improved cases cover scalar categories, argument ordinals, binding,
inline, stored, alias and formal targets, shadowing/interning, generic/imported
inner bodies, metadata, UTF-8/CRLF and result-before-inner-arity/name/ownership
failures. The 17 negative controls retain earlier outer target/result/arity
errors, indirect/native/worker/nominal/owning/provenance inner results, bad inner
arguments and existing direct return/ordinary argument explanations. Three
accepted binding/inline/generic cases retain strict native result42.

The CLI manifest checks exact JSON/human output, poisoned output preservation,
rejected publication to explicit output targets and strict accepted execution.
Graph cases preserve the old error code/span and check reason45 with the actual
outer target or its truthful absence. Existing indirect argument packet tests
cover unchanged presentation and serialization.
