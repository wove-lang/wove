<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Prepared C names

Generated C name format **v3** uses `wg`, the existing role byte, a
cached module token, `_`, and the admitted original C identifier unchanged:

```text
wgf<module-token>_store_probe_totals
```

Prepare each reached canonical module once. Compute the existing BLAKE2b-256
digest, select its **first 12 raw bytes**, interpret that prefix as a big-endian
96-bit unsigned integer, and call the [library Base62 encoder](../../../vendor/wove-lib/base/README.md)
with a minimum width of zero. Zero is `0`, and tokens have 1–17 characters.
All references, helpers, sizing and writing reuse the cached token.

[`digest.wove`](digest.wove) frames compiler identity fields and encodes full
32-byte digests as 43 digits for cache keys and native header guards.
[`filename.wove`](filename.wove) escapes uppercase Base62 letters as an
underscore followed by a lowercase letter for case-insensitive filesystems.

The existing `wove.module-identity.v1` frame contains length-prefixed fields for
the domain, source kind, complete canonical path and declared module name. It
excludes contents, source offsets, entry paths, graph order and job counts.
Lengths are unsigned 64-bit little-endian values. Retain the complete frame
beside its token and reject distinct keys producing the same token before
publication. The collision fixture injects a token into the ordinary registry;
there is no installed compiler override.

Disk sources use the loader's canonical absolute path. This is independent of
the entry directory and working directory, but deliberately sensitive to moving
a checkout. Bundled sources retain their existing logical paths; supplied graphs
retain normalized virtual paths. Source kinds have separate key domains. The
loader merges hard links by native file identity and retains the first canonical
path; importing a different hard-link spelling first can change the key. Lexical
aliases, repeated imports and renamed bindings reuse the canonical defining row.
No inode or device number is part of the name key.

Original names are copied directly. There is no hex pass, length frame, escaping,
per-symbol hash, recursive tuple spelling or duplicate encoded identity registry.
Declaration, type and specialization identity remains in the existing checked
facts. Comparisons consume original names/scopes, normalized generic tags, exact
constant bits and types, enum discriminants and operation declarations. They do
not resolve names or invoke generic checking again. Nominal identities stop
before fields; aliases follow their existing canonical references.

Only genuine generic or scope distinctions add a compact decimal rank before
the original identifier: `<module-token>_<rank>_<owner>`. The rank belongs to
that module/raw-name owner and follows exact retained facts rather than graph
rows, discovery order or worker scheduling. A temporary sort of existing row
references assigns each owner group once in O(n log n) preparation; equivalent
aliases share the same rank. No identity bytes are copied into another registry.
Structural helpers use their first
nominal leaf as a readable owner. Shapes with only builtin leaves have a separate
underscore namespace, a fixed builtin category and an owner-local rank. Existing
function-local site ordinals distinguish callback helpers before their cached
owner stem. No recursive generic or shape tuple enters the output spelling.

Prepare spellings once for a checked graph and share them across its emitted
units. Equal retained facts receive equal names regardless of traversal or job
order. Different programs with different reachable specialization sets may have
different internal ranks; generated names provide no independent-invocation ABI.
Authored native names, public exports, `main` and runtime ABI spellings retain
their existing contracts. Locals, parameters, labels and members keep their local
C scopes and existing spellings.

The live preflight compares selected native/export identifiers with actual
generated roles and cached stems. Layout selectors and retained callback,
snapshot-release and worker lists are shared by preflight, measurement and
writing. Unused helper-shaped native names remain accepted. Opaque native type
payloads, headers, members and macro bodies are not inspected. A separate
injectable declaration registry exercises collision handling; the installed
compiler does not copy every generated name into another registry.

This changes internal C display names in the existing compilation pipeline.
Per-module artifact reuse and stable runtime diagnostic file registration are
separate work. The module identity frame remains v1; only its selected digest
prefix and the generated spelling format change.

## Failure packets

Unequal module keys with the same token produce source error 102 with reason
`emit.module_identity_collision`. An exact selected native/generated spelling
collision uses `emit.generated_name_collision`. These failures retain the
original defining source span through the owned diagnostic packet. Complete
identity frames remain internal and are not reconstructed by the renderer.

## Verification

`tests/stage-2/emit/naming/` exercises forced module/declaration collisions,
exact diagnostic packets, byte encodings, checked generic facts, helper
selection, retained keys, and exact/short writer destinations. `names.wove`
checks that function and export-trampoline roles copy the same cached stem in
sizing and writing and leave the guard intact. `live/cases.jsonc` uses checked
Wove facts through the shared host runner to exercise real CLI collisions
before publication, unused helper names, original declaration spans, and
normal native cleanup. Its programs, templates and expectations are external
fixtures; saved table values supply literal substitutions and byte anchors.

The numbered-unit fixtures retain complete one-unit/serial byte equality,
repeated emission, exact and insufficient capacities, native object definitions
and imports, linking, execution and cleanup. Symbol expectations come from
checked Wove tables through the test-only supplied-graph transport, including
specializations, module storage and worker adapters. Table ordinals are lookup
facts, not components of the expected generated names.

The library tests use native evidence instead of scanning C declarations:

- The former declaration/definition spelling check is covered by the shared
  NamePlan role test and by Clang compiling and linking the complete units.
- The former wrapper-owner check is covered by the exact per-object public
  definition set in `export_unit`, with no exports defined in other objects.
- Cross-unit private references are checked as native definitions and undefined
  imports of the same symbol. The linked image has the exact export allowlist.
- Separate C consumers compile against the public header and execute against
  both serial and numbered libraries. Opaque full-byte equality, deterministic
  emission and exact/short capacity checks remain independent assertions.

## Size trade-off

Full identities and explicit component boundaries have a material size cost.
A single shared-host comparison compiled frozen compiler source `3cecc81d`,
with the same version, configuration and toolchain, through the prior `c4d563df`
producer and the native `3cecc81d` producer. Emitted C grew from 10,510,048 to
15,591,703 bytes (48.35%); optimized
products grew from 3,020,904 to 3,236,584 bytes (7.14%). Both products retained
2,610 generated symbols after optimization; their largest remaining names were
43 and 146 bytes. These symbol observations exclude typedefs and eliminated or
inlined definitions.

That one pair took 41.85 and 43.44 seconds. Its phase packets reported 162 and
176 ms for C emission and 40,171 and 42,062 ms for the existing combined native
compile/link phase. This is bounded shared-host evidence, not a causal timing
conclusion or a speedup claim. These measurements describe format v1; the
matched-input format-v2 comparison follows.

## Compact format comparison

A matched-input comparison used frozen compiler source `ae121f5c` and its
unchanged version asset, profile, flags, canonical input root and native
toolchain. The existing final compiler and the format-v2 final from `427955fd8`
compiled that same input:

| Complete artifact | Existing format | Format v2 | Reduction |
| --- | ---: | ---: | ---: |
| Emitted C | 16,035,401 bytes | 11,712,234 bytes | 26.96% |
| Native executable | 3,338,296 bytes | 3,140,616 bytes | 5.92% |

Both products report `wovec 0.0.261203.0506-ae121f5`. Each compiler's explicit C
emission equals the complete C retained by its native build. The input checkout
was clean and its source tree was unchanged. Module keys include canonical
paths, so these totals belong to that shared input root. The comparison measures
complete artifacts, including typedefs and optimized-away declarations in C;
it makes no compilation-time or speedup claim. The earlier framing measurements
above remain historical evidence.
