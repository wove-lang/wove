<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Owned-record behavior and cleanup

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete `tests/stage-2/owned_records/cases.tsv` group on actual master
`caa208ae6b236a0d718ce2b65427851fc78c80f8`.

Eight successful observations pin private emitted-C widths. Twenty-two further
prefix rows pin two includes and twenty private layout or move-helper spellings.
Replace these with the existing complete opaque emission frame, preserving
authored file/start/end coordinates and checking every payload byte against
its reported extent. Clang consumes the complete unchanged native program.
No foreign source or generated payload is parsed or inspected.

All 45 cases remain. All 37 Source rejection blocks, including eight related
move-location records, are byte-identical. Keep all eight tracked native
cleanup programs, result 42, `-Dmain=wove_test_main`, fixture assets, source
identities, output budgets, flags and suite bindings. The stock `graph-tracked`
target supplies the tracked runtime; it is not replaced with the ordinary runtime.

The successful Wove programs exercise whole and projected transfers, nested
record and fixed-slot owners, borrowing, replacement, by-value parameters,
returns, forwarding and partial moves. Imported `Holder`, `Rack` and `Payload`
aliases become `Pair`, `Bins` and `Cell`; type and extent specializations
are used across calls and nested owner fields. The same specialization sources
are also repacked in reversed file order. Its label now describes alias and
partial-move cleanup behavior. Keep both native executions and their original
entry file IDs; no fixed private spelling or definition order is required.

Distinct nominal/type-argument rejection controls remain exact, including
`specialization_mismatch.wove`, `formal_type.wove` and
`fixed_formal_nominal.wove`. Existing copy, loan, move, extent and escape
errors retain their authored primary and related coordinates.

Both complete stock group passes and their consumer controls succeed with
the same current final, SourceProbe, tracked runtime, toolchain, `-j1` and
`-O1 -fno-inline-functions`. Each pass observes 45 probe calls, 53 total
Clang calls, eight native fixture builds and eight native executions.
Probe/native status sequences are identical. Setup is outside both timed
passes. Wall/CPU are 6.54/4.67 seconds before and 5.71/4.66 seconds after;
these are single observations with normal host caches, with no speed claim.

Reused the genuine normal final from source
`4c8662ad6142fdf470d2a3942a39ace6a90358c8`, whose entire tree equals this
parent (`23a51c037178826eec625d5b0ecca754e0661911`). Literal
`wovec 0.0.261210.1907-4c8662a`, SHA256
`ac844059f0a2a4a2541d0c36562f87cf19b11a4bdde28d2c5099c0553951ea33`.
Its normal-chain image/version hashes and current SourceProbe qualification
were retained. Only this manifest and audit note change; compiler, runtime,
providers, probe, Wove fixtures and native assets are unchanged. No parent
compiler build, runner change, test framework or broad native campaign is added.
