<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The shared constant-operation authority is compared with existing native Wove
128-bit operators in one strict sanitizer executable. The selected values cross
each 32-bit limb, the 64-bit carrier boundary, the signed high bit and both
extrema, with mixed limb patterns and high-bit divisors. Their pairs exercise
wrapping, successful checked results, true checked failures, signed quotient and
remainder signs, zero divisors and MIN/-1. Byte codecs preserve signed bit
patterns without using a checked signed-to-unsigned conversion.

A separate adapter control keeps u32 wrapping and signed i64 division, and rejects a 128-bit request at
the narrower entry point. The full-width entry point also rejects the decoded
256-bit operator without requiring native 256-bit support in the fixture. Production primitives use inline four-word values and
bounded loops without per-operation heap allocation. No native source is added.
