<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Canonical generic callback leaves

The actual user header accepts an object-pointer callback, a matching typed
callback and an ordinary by-value callback. Header configuration supplies a
complete native typedef as int, double or a C struct. Every matching concrete
and generic program reads real initialized native objects and returns 42 under
strict C17/O3/ASan/UBSan. Renamed imports keep canonical type identity. Repeated
calls and the same receiver under typed/erased ABIs protect private signature
identity without inspecting generated C text.

This existing native typedef-alias capability is distinct from a field-declaring
Wove native struct. Paired concrete/generic by-value refusals keep native owners
and field-declaring records closed; readonly records, mutable/composite leaves,
scoped arguments, nominal mismatches, dynamic/retained/worker use and native ABI
mismatches retain their own boundaries. Existing callback suites also own full
stored/escape/loan diagnostic contracts.

The fix changes only how an already checked canonical type operand reaches the
existing callable leaf checks. It adds no callback category, schema, runtime
frame, dynamic receiver, TLS/context, width/source contract or provider.
