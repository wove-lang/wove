<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native integer generic arguments

The native cases cover bundled and user bridges, renamed imports, repeated and
distinct specializations, import/declaration order, and substituted fixed-array
elements with exact `u32` extents. C helpers check negative pointer differences
and a native size above `u32` where the target supports it. The cases preserve
exact nominal mismatch, unavailable type, kind and arity errors. The native
record control composes an imported native integer field through a generic pair
and a helper copy, then checks the original native values.

The fact recipes use public checked signatures under the same staged profile.
They require exactly three scalar identity instances and two pair instances,
retaining original native declaration/type facts across parameters and results.
The Wove key fixture uses the existing graph-wide native classifier, verifies
hash stability when type rows move, then injects equal native fingerprints into
checked facts and requires exact specialization lookup to keep both types apart.
