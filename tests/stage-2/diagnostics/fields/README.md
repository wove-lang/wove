<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Unknown Wove struct fields

Issue [#1447](https://github.com/wove-lang/wove/issues/1447) explains only a
completed ordinary Wove struct field lookup. The existing selector and named
initializer checks retain Source 34 and their original field-token spans.
Central reason 32, `unresolved_struct_field`, becomes `name.unresolved_field`.
JSON's owned `reference` identifies the requested name and `field` namespace;
related evidence identifies the selected struct with `struct declared here`.
Both output formats share the prepared message and inspect-declaration help.

The resolved layout already has its original file, source base and arena-wide
name node. That name's parent identifies the authored struct; the layout's
nominal declaration key is file-local and cannot index the combined tree.
This distinction preserves imported and specialized provider identity,
including same-spelled types from separate files. Write-target normalization
retains this captured context before checking the assignment value.

Native bridge views, enum variants, synthetic/non-struct layouts, malformed
names/paths/initializers, unknown receivers/types, duplicate initializers and
earlier move, loan or type failures retain their own paths. No renderer
looks up a field or guesses a spelling, deletion, rename or type conversion.
A plain numeric Source 34 remains generic without captured semantic context.

The fixed baseline has 46 programs in both output modes, captured from the
reviewed `3ae225b8` final release whose full tree equals actual master
`31180ed4efddb14724ae34bb68daa6ff8495fdc9`. The producer keeps its original
version/source attribution. Cases cover canonical reads/writes/initializers,
receiver/path/constructor shorthand, nested first-missing segments, imports,
generic bodies and records, same-spelled providers, empty structs, metadata,
physical CRLF/UTF-8, recovery and a long field name. Twenty earlier/native
negative controls and three accepted programs retain their before behavior.

The public manifest has 111 cases: 92 paired check outcomes, 16 independently
frozen cc/bin failures protecting old targets/retained C, and three native
executions returning 42. Four existing JSON/human unknown-field expectations
and two opt-in graph-context expectations adopt the new explanation. Other
Source 34 consumers keep their output and the graph protocol keeps its shape.

Fourteen standalone packet cases overwrite and release caller/provider path
and source buffers before both renderers run. They cover unavailable primary
source, absent/invalid/unknown declaration evidence, another same-spelled
provider, plain/unknown reasons, non-source locations, long names and escaped
UTF-8 paths. Exact, one-byte-short and zero output capacities, insufficient
nesting and sentinel bytes check bounded JSON output; both renderers remain
usable after failed writes and allocation growth.

No transient or owned record grows. The existing declaration location field
is named `declaration_location` for both integer requirements and struct
lookups, preserving its type, position and integer semantics. This includes
specialization keys and containing records. The public final compiler builds
the new ordinary-main packet utility through the existing Make recipe.
