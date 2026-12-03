<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Blocking shared-context batches

The public fixtures cover immutable record/array context endpoints, owning and
copyable record jobs/results, direct array jobs/results, empty input, repeated
batches and forwarded pool/context references. The native runtime fixtures
verify original context identity, ordering, real one-worker execution, cleanup
and pool reuse. Allocation/startup/result-box failures check every original job
is destroyed once and all admitted readers have finished before the trap.

The API borrows a record or array endpoint; direct shared scalars remain outside
the existing reference language. Native aliases and scoped storage are excluded
transitively. Negative cases retain exact authored spans for signature, move,
read-only, later-operand overlap and view-extent failures. The result graph cannot
retain any context loan. Process-fatal handler traps keep their existing process
semantics; the allocation/admission controls exercise the coordinator's drain.
