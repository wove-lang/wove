<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Scalar and enum options

The scalar control distinguishes present zero and false from absence, evaluates
construction once, and checks exact integer/float values through fields, fixed
array copies and initialized heap slots. The enum control checks imported nominal
identity, a present zero tag, generic payload substitution, fixed-array replacement
and direct helper arguments/results. The native control preserves integer alias
identity and long-double values using the existing opaque native oracle.

Negative controls retain authored spans for scalar/enum/native-alias mismatches,
forbidden owning-enum copying and unavailable target payloads. The callable target
control follows a prototype through presence, even when its field is unused.
Root-only mismatches also protect diagnostic retry capacity: only their intended
diagnostic may be reported. The retained record-options bare-scalar-result case
rejects a bare payload returned where an explicit option is required; its generic
wrapper is now a positive presence control.

The ordinary native manifest runner supplies strict optimized ASan/UBSan builds.
Owning enum cleanup and replacement use the existing optional-storage allocation
ledgers, sharing their exact resource graph controls rather than a new harness.
