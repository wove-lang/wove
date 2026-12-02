<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Checked-function plan controls

`make test-inspect-plan` builds the probe with the normal final compiler and
runs the external manifest through the shared host runner. Wove programs,
expected JSON values, and the Clang trap remain separate fixtures. The probe
serializes established internal facts; it is not an installed query command.

The seven cases cover repeated direct calls, borrowed-result parameter
identity, a body error after successful signatures, generic instantiation,
retained worker-queue handler identity, unresolved target selection, and a
missing native scalar category. Query planning must not invoke the trap.

`FunctionPlan` owns one request's source-linked semantic tables. Callers must
check `signatures_valid` before reading signature counts and `bodies_valid`
before reading body facts or the call-site count. Body errors preserve valid
signatures and original diagnostics, and expose no guessed partial call array.
`native_facts_missing` is an explicit capability gap; its location does not
fabricate a semantic error code. This layer does not prove native ABI/target
availability, execute compile-time values, or infer indirect runtime callers.

The planner reuses the captured graph and normal type/signature/body routines.
It does not emit C, evaluate a foreign header, perform native bridge validation,
or add navigation analysis to ordinary compilation. Uninstantiated templates,
specialization contexts and public reference-role completeness are concerns of
the following query layer, which must keep these boundaries explicit.
