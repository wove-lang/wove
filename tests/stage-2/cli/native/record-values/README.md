<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

One installed-compiler aggregate exercises native Pair, mixed larger aggregate
and opaque complete-record parameters. Types come through a separately
imported provider and a renamed selector. The native callee mutates only its
local copy, neighboring scalars keep their values, and effectful factories
arrive exactly once in source order, including a native macro that reads its
record operand twice. The C compiler owns each complete native
layout and aggregate ABI; no byte-layout or function-prototype inspector is
used. Existing native record results provide the values.

External controls preserve nominal type identity, active exclusive loans,
owner/owning-field exclusions, scalar-only byte counts and the existing record
global and fixed-array snapshot boundaries. A deliberately different native record declaration is trusted
by Wove and rejected by Clang at the real incompatible native call.
