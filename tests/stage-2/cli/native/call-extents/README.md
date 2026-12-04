<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native call constant extents

Selected and import-renamed native constants bound shared and writable caller views. A native-width constant type and entry rename preserve the original C expression. Controls cover exact and larger capacities, untouched suffix storage, count-parameter precedence and once-only effects, existing literal bounds, zero/negative/oversized native values, and rejected non-constant or inactive declarations. The oversized control would enter its native callee if high bits were truncated.
