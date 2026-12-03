<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Indirect call results at explicit returns

These cases retain the exact Source24 whole-call primary while explaining a
closed scalar result mismatch with the existing `return.type_mismatch` reason.
The already checked callable shape supplies the actual result type. Only the
actual caller's returns annotation supplies optional declaration evidence;
interned callable signatures supply no selected provider or formal provenance.

The 21 improved cases cover bindings, aliases, formals, inline targets with and
without arguments, metadata, shadowing, interned signatures, imported/generic
bodies, UTF-8/CRLF, and result-before-argument/arity/name failures. The 11 negative
controls preserve non-return, target, argument, arity, native, and void outcomes.
Three accepted binding/inline/alias-formal cases retain strict native result42.

The CLI manifest checks exact JSON/human output, poisoned output preservation,
and rejected publication to explicit output targets. Graph cases retain the
original error code/span and the actual caller's annotation or its truthful
absence. Existing owned return-packet tests cover the unchanged presentation
and serialization contract.
