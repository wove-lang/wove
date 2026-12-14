<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Darwin explicit-locale numeric values

Exercise all four actual value-only APIs through bundled and user bridges with
valid representable inputs, exact native integer widths, signed floating zero
and native errno parity. Use a mandatory real C locale and optional real French
numeric locale; no global-locale substitute. Check native long/long-long values
beyond 32 bits, original source preservation, and released text/locale loans.
The stock runner retains all three standards and all four profile shards.
