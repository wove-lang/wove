<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Shared type prefixes

`structure.wove` compares canonical type trees with recursive shared/array
prefixes, including named and generic targets, fixed extents, parenthesized
operands, and delimiter-adjacent canonical forms. The comparison normalizes
only the two shared-head encodings. It checks every parent/child/sibling link,
row count, authored span, short-capacity no-write contract, opaque metadata,
and raw formatter idempotence.

`cases.tsv` executes descriptor rows, fixed views, generic record references,
borrowed fields/results, and native byte contracts with the existing ownership
and return-origin rules. The Seed shares its supported views/native fixtures;
its nominal `mutT` case confirms that `&mutT` means shared `mutT`.

Malformed type fixtures and compound value prefixes must reject. Bare `&name`
and canonical value borrows retain their existing suites. The existing native
shared-syntax scalar `&u8` fixture still rejects under the canonical capability
limit, now identifying its target `u8` at bytes 165..167 after type recognition.
