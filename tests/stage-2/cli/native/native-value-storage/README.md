<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Native values retain their defining type and representation through concrete
fields, generic fields, fixed and owned arrays, nested layouts and helper
parameters/results. Existing opaque native factories and consumers observe
copies, aggregate values, scalar typedefs and complete records with no exposed
fields. Two record declarations deliberately spell the same C type while
remaining distinct Wove types.

The resource companion adds a native value field to the existing generic owner
lifecycle test. Its original drop order, per-resource destructor counts and live
resource checks remain observable after extraction, refill, replacement and
whole-record movement.

The negative controls retain exact nominal field/fixed-element mismatches,
owning-record copy rejection, overlapping loans and the initialization guard for
an unfilled owning wrapper. Clang still rejects an incomplete native type stored
by value. All native assets are reused unchanged from existing groups;
the stock runner uses strict warnings and sanitizers without inspecting native
source here.
