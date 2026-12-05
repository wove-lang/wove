<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

`NativeWork` owns the generation plan, original unit descriptors, exact packed
commands and stream paths, environments, configured `argv[0]`, working
directory, image path, and retained-C path. `NativePreparation` keeps that owner
and its real process receipts alive until publication or stage cleanup.

Production consumes the explicit module manifest and compiles one include unit
per effective native worker, bounded by actual inputs. The automatic jobs=0
budget is twice the detected logical CPU count; every positive explicit jobs
value is used unchanged for the prepared generation and execution budget. Each `unit-N.c` includes
its assigned original module/support C files in manifest order and produces
`unit-N.o`. Cached-ID module `.c` and `.h` files retain their original bytes and
semantic owners in the same flat directory. The version-three manifest records
exact include membership and runtime/product provenance. One ordered link uses
only the prepared unit objects and existing external inputs.

The `ObjectJob` coordinator launches these ordinary compiler processes
synchronously in the caller's working directory. One lazy compile/link pool
accepts only owned positive-PID reap jobs; it never borrows or clones prepared
command metadata. The coordinator stays outside that pool at every budget,
including jobs=1. It collects all currently ready receipts before each refill,
blocks on any owned completion when full, stops admission on observed failure,
and drains all accepted children. Rejected positive-PID submissions are reaped
synchronously before returning the admission error. Target selection, header
AST probes and scalar-type prefix observations use that same execution cwd;
their source and capture locations stay in the private output tree. Every compile receives
absolute generated source and object paths with an explicit `-o`; the ordered
link also receives absolute generated objects and output. Caller-relative
include paths, response files, depfiles and foreign inputs retain their original
meaning. Generated asset search paths remain separate and absolute. Jobs=1 uses
one include unit and runs one child at a time; jobs=0 resolves automatic sizing
before generation and execution.
Unavailable CPU observations fall back to one; automatic budgets saturate at the
graph's signed row bound.

Ordinary objects remain in the owned module tree through publication. Debug
objects compile into their explicit source-adjacent slots. After all objects and
native header traces are checked, they move into their exclusive reserved final
slots before linking. The prepared C/header inventory then moves beside those
objects, with its manifest marker last. Darwin object references stay stable
through image publication. No C/header copies or object-name reconstruction are needed.
The full unsigned worker budget bounds live slots; allocation depends on actual
work. Generic object jobs and ordered links remain available to their standalone
runner fixtures, with original IDs and explicit product owners.

A queue slot is never a diagnostic unit ID. Receipts preserve actual positive
PIDs and statuses for the attempted prefix, including launch failure and the
complete child drain. An unattempted unit has no child evidence. First failure
and captured diagnostics retain original work order. Publication uses the owned
retained-C path, and any failed build preserves previous public artifacts.

The driver does not inspect C syntax, certify split contexts, retain certificate
journals, or reinterpret preprocessor output. Bridge declarations are trusted;
Wove enforces their Wove type and lifetime contracts, and Clang processes the
emitted native calls. The executor retains its existing process scheduler and publication contract.
