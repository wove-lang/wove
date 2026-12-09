<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Fieldless enum seed transport

The compiler's typed token migration needs nominal nullary values, a default
first variant, copyable record and array storage, field mutation, typed helper
parameters/results, and exhaustive or final-wildcard statement matches.
`transport.wove` exercises those together through an imported renamed enum and
returns 42. The same source runs under the trusted seed and final compiler.
The existing worker tests retain their separate empty-or-record payload contract.

This seed prerequisite uses Stage 2's signed ordinal representation. Serialized
compiler domains retain their numeric meanings through explicit boundary codecs;
variant ordinals are not a replacement for their public codes. Owning payloads
and match expressions are outside this compiler-use slice.
