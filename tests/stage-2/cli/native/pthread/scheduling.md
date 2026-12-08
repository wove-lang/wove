<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Current-thread scheduling

Both origins import canonical `pthread.Thread` and `sched.Parameters` directly.
The getter writes distinct policy and parameter fields inside guarded storage;
the setter accepts an immutable shared record. Native C calls supply expected
policy, priority, integer status and errno. Reapplication uses only the captured
current settings, allowing native privilege failures, and a negative policy
request must fail. Independent native queries verify state afterward.

The fixture creates no threads, selects no different valid scheduling policy,
uses no expired identity and imposes no timing threshold. Semantic comparisons
avoid native padding or guessed widths. Separate source cases cover both output
permissions, canonical record identity, shared setter input and overlapping
policy/record outputs; the existing runners own actual header/profile visibility.
