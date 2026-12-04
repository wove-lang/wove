<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compile-time receiver parity

The three value fixtures cover the same 22 exact i32/u32 words through canonical,
named and parenthesized arithmetic. The independent native output bridge exposes
all 32 bits; the expected hexadecimal lines cover both high-bit domains, wrapping,
checked boundaries, division/remainder and a zero-argument suffix chain. C11,
C17 and C23 runs retain strict warnings and ASan/UBSan.

The imported fixture follows renamed values through a second module, forward
constants, a transparent declaration group, static array storage and a fixed
extent. The group fixture keeps disabled and cfg-unselected computations inert.
Negative JSON/human rows retain authored spans, including the defining imported
file. Runtime calls, conversions, borrowing, unsupported exact widths, arbitrary
grouping and detached suffixes do not become constant expressions.
