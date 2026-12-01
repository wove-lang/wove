<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Probe accounting core

`model.wove`, `account.wove` and `work.wove` account injected readings with a
fixed table of semantic operation/role/stage keys and eight tagged scope slots.
Inclusive operation totals, covered unions, excess overlap, outside work and
the unassigned public probe remainder stay separate. Each clock dimension
retains its own availability. `clock.wove` reads monotonic wall time and
`RUSAGE_SELF` CPU; `measure.wove` guards disabled and finished collectors before
sampling either clock.

`initialize_probe_attribution` prepares scalar state in a zeroed lexical root.
Its `enabled` flag retains explicit opt-in intent. `arm_probe_attribution`
initializes the fixed rows once; `ready` indicates that collection may start.
Disabled preparation does not touch the rows. The existing
`begin_probe_attribution(enabled)` factory prepares and arms the standalone
collector through these same functions.

`InvocationTelemetry` in `../timing.wove` owns the ordinary phase array and one
inline collector. Its factory returns a zero collector field. Call
`initialize_invocation_telemetry` only after the caller owns that result. Late
timing enablement arms that existing field without assigning a collector value.
All subsequent access uses owner or field loans. Exact-extent row/scope helpers
copy only the selected small record.

Root formation still has aggregate zero/constructor/return paths. Generated C
can materialize a collector temporary and an owner aggregate; source code does
not promise copy elision or a single physical zeroing operation. Post-formation
helpers take pointer or array loans and never receive or return a whole live
collector.

Ordinary timing finishes into a small `CommandTimingSnapshot`. Its format and
write helpers read retained phase rows without clocks or mutation. Terminal
owner helpers finish ordinary timing first, then explicitly close any final
open probe window and finish the collector at the same final probe reading.

This core layer does not propagate the owner through compiler commands, observe
command-wide phase transitions, hook capture/decode operations or produce public
attribution output. The prototype reporter is excluded.

Deterministic fixtures are under `tests/stage-2/probe_attribution/`. The normal
Runtime suite includes `make test-stage-2-probe-attribution`, which runs
`cases.jsonc` and `core-cases.jsonc` with the existing
`tests/support/native/run.py` runner. The fixtures cover retained accounting and
clock cases, exact ordinary snapshot bytes, in-place late arming, disabled clock
guards, and phase-owner cleanup on normal and early paths. The C ownership probe
accounts separately for the existing host argv rows when more than one argument
is supplied.
