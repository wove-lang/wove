<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# One frozen Native CLI observation

This diagnostic branch runs the unchanged full Native CLI target on source
`8ec877eb47a2ecfa4de9c81ceecc00b9acfd8df1`, under its ordinary `ubuntu-26.04`
worker, `nproc` Make budget and original optimization/sanitizer flags.
It is not a qualification gate or an ordinary timing comparison.

The recipe observer and Clang recorder reuse the observational harness at
`13062c79ed1ea31e7bed14ce39ca644a8a880def`. They time actual child execution,
not buffered CI output. Make target identity is exported by a separate
observation include; the pinned source checkout is not edited.

Recipe child CPU includes its descendants. Python command records and Clang
records are nested breakdowns and must not be added to recipe CPU. Concurrent
Python calls retain real wall intervals but omit individually ambiguous child
CPU. Target recipe spans begin at the first observed recipe command and end
at the last; dependency waiting is separate. A cold compiler build remains
part of this full workload, as in ordinary Native CLI CI.

The artifact retains all commands, statuses, intervals, Clang operands,
source identities, raw output, worker affinity, cgroup quota/throttling and
CPU pressure samples. Separate Linux no-op calibration and recorder self CPU
make observer work visible. The total is instrumented: it includes observer
startup, imports, locking and sampling. No fixed overhead subtraction or
causal claim about the prior adjacent CI jobs is warranted.
