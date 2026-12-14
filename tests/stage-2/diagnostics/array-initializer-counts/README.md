<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

These cases keep exact JSON and human bytes for the original fixed-constructor
count rejection, including full u32 extents. A list requires its declared
extent's number of values. A repeat requires exactly one value even at extent
zero; an empty zero-extent list succeeds.

The same count guard still runs after complete result/layout/extent/element
and owning-repeat checks and before child value checks. Missing values beat
unknown names, incompatible values and out-of-range literals; matching counts
reach those existing child errors. Nominal/native elements add no type claim.
Function, module, nested and imported physical CRLF/UTF-8 primaries retain
their defining source bytes. Failed check/build/format keeps prior inputs,
output/cache bytes and open descriptors. The matching runtime case reads
actual list storage and returns 42.

The packet unit covers known zero, unavailable fields independently, atomic
negative signed-input rejection, full-range unsigned rendering, wrong
namespace/warning/argv fallback and bounded writes. Existing call, return,
field and enum count packet suites retain their public snapshots.
