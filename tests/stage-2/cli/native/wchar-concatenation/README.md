<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Original `wcscat` and `wcsncat` calls use canonical native WChar views,
original native counts and destination-start cursor results. The bundled and
equivalent project declarations run under C11/C17/C23 and the existing four
feature profiles, distributed by the stock four-shard header owner.

The native oracle replays each original API into independent complete storage.
It checks all output elements and guards, unchanged source, result address and
errno. Argument effects remain once in destination/source/count order. Positive
cases cover exact fit, empty destination/source, extra capacity without padding,
zero count with genuine backing, count-limited logical input without a NUL in
its view, and early NUL with a larger/native-maximum count. Wide values contain
zero bytes while remaining nonzero elements. Every reference source has a NUL
inside its physical backing; the earlier incomplete native reference is neither
rerun nor claimed as qualified by these controls.

Source ownership can retire while a copied destination result remains live;
destination write/retirement, overlap, readonly access and independent nominal
elements retain their existing exclusions. Fatal logical-view controls use fixed
local arrays and physically valid native backing, without an unsafe preliminary
reference call. Exact authored spans distinguish destination termination,
insufficient combined capacity and source exhaustion, including their ordering.
No wrapper, native argument substitution, copied call input, generated-C layout
assertion or pointer-access authority is added.
