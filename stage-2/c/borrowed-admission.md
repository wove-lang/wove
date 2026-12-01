<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Borrowed descriptor type admission

This is the first implementation checkpoint of
[#1199](https://github.com/wove-lang/wove/issues/1199), following
[the descriptor design](borrowed-descriptors.md). It validates declarations and
native carrier facts. Its original checkpoint kept value routes closed;
[enforcement](borrowed-enforcement.md) now admits the supported direct routes.
The bundled descriptor providers remain disabled.

```wove
(type Descriptor
    (:pragma (c-ext-borrowed (owner Owner) (invalid 0)))
    (c-type "native_descriptor_t"))
```

The marker requires exactly one owner and the untyped literal `0`, in either
clause order. Its owner resolves to the canonical declaration of an existing
pointer-handle `c-ext-owned` type. Later declarations and private renamed bridge
dependencies use that same identity. Storage owners, borrowed owners, missing
owners and conflicting ownership or exact-scalar markers are rejected. An
internal owner dependency does not publish an Owner name to the importing module.

`ScalarRecord` keeps its existing fields. The named borrowed category uses
`count = -7`, `first` is the canonical flattened owner declaration, and `native`
is the descriptor's original C literal. Each logical descriptor retains its own
identity even when two declarations use one C typedef. The nominal type code
stays outside the native integer interval. Observing an integer carrier cannot
rewrite this category to an ordinary scalar.

The existing scalar observation includes private typedef witnesses whose names
share its fresh enum filter. The reader frames adjacent JSON values and matches
the exact generated identities independently of document order. A complete
semantic type tree must end in an integer `BuiltinType` or `BitIntType` through
supported typedef and qualifier wrappers. `EnumType` is rejected, including
anonymous enums that Clang renders using a typedef name. Missing, extra,
duplicate or unsupported trees fail closed.

The companion `sizeof(*((T*)0) | *((T*)0))` expression requires an actual integer
operand in C and names the same private typedef. It is unevaluated; no native
pointer is dereferenced at runtime. Pointer casts preserve typedef identity and
qualifiers that Clang may remove from value casts. The same observation reuses
the existing generic pointer/destructor assertion for the canonical Owner,
including when only the descriptor is selected. No extra Clang process or
header-specific behavior is added. Ordinary scalar-only probes retain their
existing emitted bytes and single-enum reader path. Native C failures retain
Clang's diagnostics.

Native parameter/result/value lookup and ordinary resolved value lookup reject
the borrowed category before it can acquire an unchecked value ABI. Formals,
results, optionals, aggregates, generic substitutions, callable signatures,
construction and numeric conversions remain closed. This checkpoint does not
implement provenance, paired formals, optional construction or native result
adaptation. Those layers must extend the existing loan paths together before
these gates can be opened.

Focused checks are `make test-stage-2-borrowed` and the native manifest
`tests/stage-2/cli/native/borrowed-types/cases.tsv`. They cover canonical table
identity, captured semantic witnesses, malformed contracts, hidden owners and
closed value routes. Native invalid cases are check-only. The only executable
native controls return `42` without creating a descriptor value.
