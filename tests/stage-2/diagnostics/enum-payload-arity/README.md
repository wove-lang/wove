<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Enum payload arity diagnostics

Reason 58 explains the existing enum constructor arity rejection with the
selected variant's expected payload shape: zero or exactly one. The supplied
total stays unavailable. Both renderers share the captured expected-only facts;
neither output publishes numeric supplied/argument counts or declaration labels.

The 38 paired programs cover canonical, dotted and short constructors; unit,
missing and excess payloads; one and many extra operands; nested expressions;
metadata; owning and native aliases; generic and imported origins; UTF8/CRLF;
and valid constructions. Unknown types/variants, incompatible results, malformed
metadata and missing ownership moves retain their earlier diagnostic and span.

The native CLI manifest adds JSON/human checks, selected check/cc/bin failures,
poisoned output preservation and five strict accepted native runs. The graph
manifest checks 31 rejecting programs with context capture. Native aliases need
facts absent from the lightweight graph probe and are covered by the public CLI.
The packet unit checks 18 valid/malformed contexts, stale provenance, owned byte
snapshots and exact/short/zero bounded writes. Expected-only contexts require
expected zero/one and supplied -1; other count packets retain generic fallback.
