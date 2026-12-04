<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

One C17 X/Open context per provider origin exercises the same explicit byte
access policy for bundled `swab` and a user-defined effectful native function.
The aggregate includes native-width minimum/-1/zero, positive even/odd counts,
a built-in signed count, once-only scalar evaluation in order, unchanged
native argument forwarding, native entry effects, suffix guards and normal
plus early owned-context destruction. The odd unmatched swab byte is unread.

One fatal-control executable per origin isolates input/output positive bounds
and strict `c-ext-bytes` negative-count rejection, including positive native-width
overflow and built-in signed bounds. Check-only controls preserve
ordinary element types, writable output, explicit null exclusion, exclusive-loan overlap and
the count-only policy's declared arity. No resource/session state or alternate
compiler runner is needed.
