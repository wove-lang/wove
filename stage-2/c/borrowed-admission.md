<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Borrowed descriptor type admission

The original [#1199](https://github.com/wove-lang/wove/issues/1199) admission
checkpoint preceded [provenance](borrowed-provenance.md) and
[enforcement](borrowed-enforcement.md). Its integer-only native witness checks
are historical, not the current trusted-bridge admission contract. Bundled
explicit-locale Class and Transform use the same generic contract as user bridges.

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

The logical borrowed category preserves the defining declaration, canonical
owner and original C spelling. Two logical descriptors remain distinct even
when they use one native typedef. The carrier never turns the descriptor into
an ordinary numeric value or gives it ownership of native storage.

The bridge author supplies the native carrier and invalid-zero contract. Wove
does not require an integer representation, inspect native header text or prove
compatibility with the declared C prototype. Check-only carrier admission is
not proof that every carrier supports native optional operations. Clang owns
the emitted carrier assignment, `(T)0` comparison and actual calls; unsupported
native declarations fail through its ordinary diagnostics. No fixed-width
integer or pointer surrogate carries descriptor bits.

Native factories return `(optional Descriptor) (from owner)`. The supported
direct Wove value routes retain the owner's provenance through immutable
bindings, helpers and optional operations; paired consumers require the same
owner. Unsupported storage, construction and conversions remain closed as
documented in [enforcement](borrowed-enforcement.md).

Focused checks are `make test-stage-2-borrowed` and the existing native manifest
`tests/stage-2/cli/native/borrowed-types/cases.tsv`. That manifest already admits
pointer, enum, floating and record carrier declarations at check time; those
expectations are not native execution or validity guarantees. Provider runtime
fixtures separately exercise their actual native carriers and live-owner rules.
