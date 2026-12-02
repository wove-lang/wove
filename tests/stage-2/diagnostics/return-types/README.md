<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Concrete scalar return types

Issue [#1506](https://github.com/wove-lang/wove/issues/1506) preserves the
builtin expected/actual names already captured when the checked return
operand itself fails. Central reason 34, `scalar_return_type_mismatch`, is
public `return.type_mismatch`. Source 24, original primary byte spans and
rejection order remain unchanged. The checked function result confirms the
captured expectation; a nested argument or operator failure cannot acquire
return-root context.

The existing `ArgumentTypeFacts` transport uses ordinal zero and no parameter
identity for return facts. No record grows. JSON exposes `expected_type` and
`actual_type`, and human output uses the same owned message. Neither output
invents an argument index, called name, cast, deletion or replacement value.
A matching direct builtin annotation in the actual function can supply a
`return type declared here` note in its original file. A substituted type
spelling supplies no invented annotation evidence.

The independent baseline uses actual master `917a1b11`, with the retained
reviewed release honestly identified as `0.0.261201.2101-bce6ecb`; its compiler,
runtime and provider inputs match that master. Thirty-seven programs freeze
74 JSON/human observations before adopting authored type facts. They cover
integer/float width and sign, bool, literal forms, local/mutable/parameter
and scalar-pointee reads, metadata, imported and specialized bodies, UTF-8
paths and three physical CRLF files. Fourteen unrelated/valid programs retain
their baseline contracts. Nested call results without retained facts,
operators, arity, resolution, malformed forms and return-presence failures
keep their separate explanations. Six graph controls additionally pin the
reason, unchanged primary coordinates and optional original annotation.

The public manifest has 92 cases: the 74 paired observations, 16 independently
frozen cc/bin failures preserving previous output bytes/mode and retained C,
and two native calls returning 42. The consumer audit includes recovery and
multi-entry records, timing JSON encoded inside stderr, file-backed Unicode
human output, and the structured emission checker. Only checked return-root
failures adopt the new facts; other records in the same streams keep their
existing codes, spans and explanations. The emission checker compares explicit
additional diagnostic fields without overriding its established primary
contract.

The standalone `return_types.wove` packet test uses Make's shared final
compiler rule. Twenty scenarios overwrite and release primary and annotation
buffers and mutate the caller's context before both presentations. They cover
missing/unavailable/invalid optional evidence, malformed scalar facts,
argument-only context, argv/plain/unknown reasons, suppressed forged called
bindings, wide types and escaped long paths. Exact, one-byte-short and zero
JSON capacities, inadequate nesting, sentinels and rendering after failures
protect the owned packet and its caller's buffer boundaries.
