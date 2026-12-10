<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Scalar stdlib follow-ons

The standard native-header runner checks bundled and equivalent user declarations
in C11/C17/C23 and all four normal feature profiles, with four context shards.
Native declaration queries select visible positive cases; explicit unavailable
profiles retain native Clang failures. No wrapper or synthetic seed replaces a
native call.

`l64a` exercises public radix-64 text for zero, alphabet/carry values, six digits,
and the low native word on a wider `long`. The native oracle compares a separate
libc call using the original value. An earlier owned snapshot survives direct
native static-buffer reuse, and mutating that Wove snapshot does not affect a
later native result. Zero must be present and empty, independently of native null.
All inputs remain nonnegative and calls are serialized through each copy.

`sranddev` actually reseeds libc's shared `rand` generator. Its native output
range and explicit `srand` repeatability remain observable after device reseeding.
No test requires two random samples or seeds to differ. The API has no native
arguments or result to narrow.

Executing cases use O3/ASan/UBSan and strict warnings. C owns native availability
and prototype errors. These declarations use existing scalar and explicit string
snapshot capabilities and need neither generic-array nor callback-leaf fix.
Collection callback width/source authority remains separate.
