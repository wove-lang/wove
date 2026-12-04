<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

`NativeWork` owns the generation plan, original unit descriptors, exact packed
commands and stream paths, environments, configured `argv[0]`, working
directory, image path, and retained-C path. `NativePreparation` keeps that owner
and its real process receipts alive until publication or stage cleanup.

Production consumes the explicit module manifest and prepares one serial command
per primary C input plus one ordered link. Cached-ID `.c`, `.h`, and `.o` files
share one flat directory. The existing `ObjectJob` launch, poll, and drain engine
executes the prepared commands in the original working directory.

Ordinary objects remain in the owned module tree through publication. Debug
objects occupy their exclusive final directory before compilation. After native
header checking and linking, the prepared C/header inventory moves beside those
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
emitted native calls. This executor adds no cache lookup, fragment consumer, or
additional scheduler.
