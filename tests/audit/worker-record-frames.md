<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Worker-record behavior and fault contracts

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined
`tests/stage-2/worker_records/cases.tsv` and `ledger.tsv` on actual master
`06e8adff76d76651ee626a25c710b791df37a585`.

Twelve successful frames freeze generated-C byte sizes. Replace only those
widths with complete opaque frames, preserving authored file/start/end
coordinates. All 29 records remain. All 17 Source rejection blocks and three
related move-location records are byte-identical. All native recipes, macros,
assets, modes, budgets, source identities, argv, streams and results remain.
No foreign source or generated payload is parsed or inspected.

Keep all 12 native programs and 38 execution vectors. The ordinary cases
retain their ordinary runtime, exact nominal job/result checks, queue and
pool behavior, fallible transfer and exact empty-queue bounds trap.
The six ledger programs retain all 32 vectors, including 14 exact failure
stderr records covering allocation, submission, start, join and permit paths.
Record packing, partial launch failure, rejected owners, FIFO ordering,
early retirement and exactly-once nested cleanup remain native contracts.

The ledger uses the existing stock worker runtime object, compiled with
`pthread_create`/`pthread_join` and `malloc`/`free`/`calloc` fixture
interception. It is not replaced with the ordinary or tracked runtime.
Preserve every original `-pthread`, include, entry-rename and scenario macro
flag. The full stock target additionally retains numbered workers, public
worker CLI, host allocation/thread failures, queue/pool/unsupported-platform
probes and worker-context identity/cancellation controls.

Prepared the existing stock facts/runtime/probe prerequisites once outside
timing and retained their hashes; they are unchanged across both passes.
Reuse the qualified current final, SourceProbe and ordinary runtime.
Both complete `test-stage-2-workers` passes succeed with the same toolchain,
`-j1`, default `-O1 -fno-inline-functions` and unchanged per-recipe flags.
The affected graph consumers observe 29 probes, 12 native builds and
38 executions each, with identical per-manifest status sequences.
The entire stock target observes 281 Clang calls in each pass.
The Python process observer covers graph launches only; other launch counts
are not inferred. Wall/CPU are 48.59/35.26 seconds before and 45.58/35.57
seconds after, single observations with normal host caches and no speed claim.

Genuine final source `573bb06dc418d5c8d61eeb98d22b2b9eaa5346d6`,
literal `wovec 0.0.261210.1930-573bb06`, SHA256
`561ac8cd7b8157e1e82ac1593f52a8713f0b6b53a700db6d25223d49ce2f576e`.
Producer-to-parent changes are only the merged variadic test manifests;
compiler, runtime, providers and fixture inputs match. The existing current
SourceProbe was built at `122c3cea`; its aggregate-manifest/audit differences
do not change probe inputs. No parent compiler or duplicate probe build.
Numbered-worker assertions are preserved for their separate contract audit.
