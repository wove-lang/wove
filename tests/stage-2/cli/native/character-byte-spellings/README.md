<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Character byte spellings

Part of #3119 under #826. Only scan_character's original closed nonescape
payload failure gains source.character_byte_spelling_required at Source25 and
the whole token span. Source2/3/5, planner defensive errors, constant-internal
status23, other Source25 reasons, types and Character-pattern failures remain
separate. No grammar, decoder, Unicode-validity, cardinality or range inference
is added. The byte contract follows historical #377.

Exact check/format snapshots and preservation cases cover empty, multiple,
raw UTF-8 and raw control payloads across runtime/static contexts. Literal
backslashes in help stay exact. A native counterpart verifies accepted printable
ASCII, named and exact hex escapes including E9/FF, in i32/u8 and static routes.
The shared owned packet protects reason-only evidence after source/path overwrite,
honest unavailable source, foreign codes, warnings and invalid primaries.

The former character-out-of-range fixture is renamed character-raw-unicode:
its raw U+0100 spelling fails in the scanner before u8 typing, exactly as it does
in i32. It protects representation rejection, not destination-range behavior.
