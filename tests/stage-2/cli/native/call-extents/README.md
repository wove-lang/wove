<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native call constant extents

Selected and import-renamed native constants bound shared and writable caller views. A native-width constant type and entry rename preserve the original C expression. Controls cover exact and larger capacities, untouched suffix storage, count-parameter precedence and once-only effects, existing literal bounds, zero/negative/oversized native values, and rejected non-constant or inactive declarations. The oversized control would enter its native callee if high bits were truncated.

`imported-cases.tsv` composes ordinary declaring-module imports with native call
bounds. Renamed live values retain their original C name, native integer type
and private include prerequisites even when the callable's header does not include
the value header. Native counters distinguish one read after later actual effects,
changes between calls, original writes/untouched guards and zero reads for null.
Bridge-local declarations and private constant aliases retain precedence. Hidden,
caller-only, missing, inactive and ordinary Wove values cannot supply the bound;
readonly/mutable globals, converted/floating macros and inline layouts remain
rejected. Native absence fails in Clang even for a null-only call, preserving the
previous executable without evaluating the absent bound.

`header-only-graphs.tsv` supplies the callable provider without a Wove-file edge.
The ordinary graph activates that declaring module, resolves its renamed value
import, and retries the original native selection. Existing native read counters,
argument effects and caller-storage guards verify the resulting call; the runner
validates the full emission frame without freezing its C byte length.
