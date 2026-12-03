<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Callable results at ordinary argument roots

These cases preserve Source24 and the whole inner-call primary while explaining
an already checked callable result mismatch with `call.argument_type_mismatch`.
The ordinary outer call has already admitted its target, result and fixed arity.
Its retained selected signature supplies the actual formal and optional type
annotation. Callable layout interning supplies no inner provider provenance.

The 23 improved cases cover scalar categories, argument ordinals, binding,
inline, stored, alias and formal targets, shadowing/interning, metadata,
UTF-8/CRLF, imported declarations, a generic enclosing body and result precedence
before inner missing/extra/bad/unresolved arguments. The 21 negative controls
retain outer target/arity and earlier operand errors, matching-result inner
argument/arity failures, other consumer roles, unrelated deferred conditional/field errors, native and worker calls, caller
provenance and unsupported nominal/owning function references. Three matching
binding/inline/formal programs retain strict native result42.

Inline forwarders require the exact pending indirect call, original failed
root/target and copied expected type. Other deferred roles acquire no proof.
The existing argument context performs its single bounded error-only ordinal
zip, and both renderers consume the same owned diagnostic.

CLI cases assert exact JSON/human output, poisoned output preservation and
rejected publication to explicit output paths. Graph cases preserve the old
error rows and check reason12 with the real outer binding/annotation. Existing
argument packet units cover unchanged transport and presentation.
