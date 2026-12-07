<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Reserve capacity diagnostics

Reason 55 explains the direct capacity root of completed reserve and
try-reserve operations. The receiver is an owning array and the retained
requirement is always u32, independently of its element representation.
Original Source24 codes and byte spans remain unchanged.

The 64 paired CLI programs cover all 17 other closed scalar types, both
operations and spellings, locals, generic/imported origins, indexed and field
receivers, metadata, UTF8/CRLF, and builtin, record, enum, native and nested
owning element types. Earlier receiver, arity, loan, result, literal, operator
and call failures retain their observations; getter, remove, truncate,
allocation and pushed values keep their separate roles. Three accepted cases
also run with strict warnings and sanitizers.

Graph rows preserve the source-probe phase: its native-alias declarations
lack native lowering facts and keep their original import error. The public
CLI native-owner case independently reaches and proves the capacity mismatch.
The packet unit checks 17 valid/malformed contexts, fixed expected u32,
stale provenance/count normalization, copied ownership and bounded writers.

## Selected call results

Issue [#2295](https://github.com/wove-lang/wove/issues/2295) retains reason 55
for an ordinary direct or checked callable result at the exact capacity of
an already checked reserve/try-reserve operation. The existing projector
requires its original call span and closed u32 mismatch, the direct capacity
link and the checked owning receiver after shape, permissions and result
admission. Both existing deferred exits publish that same rejection proof.

The selected-call fixtures cover canonical/receiver spellings, formal and
imported targets, Boolean results, result-before-later-argument order and
unchanged matching-result argument/arity/resolution, moved receiver and
native/nominal exclusions. Existing literal-capacity controls remain in use.
The old call-result pair and graph deliberately adopt reason 55 at bytes
295..305. The call-argument pair/graph also adopts reason 55 at bytes 308..323:
its wrong result already rejects before the later bad argument. Every other
retained expectation stays exact. The related accepted
allocation fixture checks u32 calls through all eight operation spellings.
Native results use the public compiler's real header context; no native
compatibility is inferred by the source-only graph probe. No element/value,
store, ownership, type admission or diagnostic reason changes.
