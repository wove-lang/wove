<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Prepared C names

Module naming uses BLAKE2b-256 and its existing 43-character padded Base62
encoding. Prepare each reached canonical defining module once; reuse its token
across symbols, references, helpers, measurement and writing. Existing FNV
fingerprints and dense checker rows remain lookup aids.

The versioned identity frame contains length-prefixed fields for the domain,
source kind, canonical path and declared module name. It excludes contents,
source offsets, entry paths, working directories, graph order and job counts.
Lengths are unsigned 64-bit little-endian values. Retain the complete frame
beside its encoded token, and reject distinct keys with the same token before
publishing C. The collision fixture supplies a token to the ordinary registry;
there is no installed compiler override.

Disk sources use the loader's canonical absolute path. This is independent of
the entry's directory and current working directory, but deliberately sensitive
to moving a checkout. Bundled sources retain the existing logical paths from
`driver/bundled_paths.wove`; supplied graphs retain normalized virtual paths.
The three source kinds have separate key domains. The loader currently merges
hard links by native file identity and retains the first canonical path. That
existing first-path boundary remains: importing a different hard-link spelling
first can change the module key. Lexical aliases, repeated imports and renamed
import bindings reuse the canonical defining row. No inode or device number is
part of the name key.

Named declarations combine the cached module token with a distinct role and
injectively encoded, length-framed name components. Helpers belong to a stable
declaration and role; body-local callsite ordinals may distinguish its helpers.
Specializations belong to their template's defining module and retain canonical
type, typed constant bit-pattern and operation declaration components. These
suffixes are interned once without another hash.

Shared structural layouts have no requesting-module owner. They use a fixed
compiler namespace and reversible canonical shape spelling. Nominal leaves use
their cached defining-module token and declaration key; nominal identities stop
before their fields. This is the explicit exception to real-module prefixes.
Neither first-use order nor a graph-wide ordinal determines a suffix.

Authored native names, exports, `main` and runtime ABI spellings are preserved.
Known exact declared-name collisions reject before publication. Hidden header
names and native semantics remain Clang's responsibility. The namespace never
grows an extra graph-wide `w` prefix after an unrelated native declaration.

Global spelling is `wg`, one role byte, `_`, and the cached stem. A module
component has exactly 43 Base62 characters; declaration components carry their
byte lengths and hex-encoded bytes. Structural type constructors have distinct
tags and recursive framed operands; nominal leaves stop at the defining key.
Typed constant arguments include their exact type and bits, and operation
arguments include the operation's defining declaration key. A helper extends
its owning declaration stem with a distinct helper tag and its body-local site.
These boundaries make the construction reversible. Unknown or inconsistent
checked facts fail preparation instead of falling back to an ordinal. Locals,
parameters and aggregate members live in their own C scopes and retain local
ordinals or authored member names; they do not supply a global identity.

The live preflight compares selected authored native/export identifiers with
actual generated roles and complete cached stems. Layout-use flags and ordered
callback, snapshot-release and worker selections are prepared once in the
entry's real binding workspace, then reused by preflight, measurement and
writing. An unused helper-shaped native name is accepted. Ordinary owning
layouts still define take/drop helpers without an operation-use flag; unused
record options do not define helpers. Opaque native type payloads, member
names, header contents and macro bodies are not inspected.

No second registry copies every generated name. Injectivity uses the retained
full canonical keys and the live full-key/module-token collision check. The
separate injectable declaration registry tests adversarial key/name collisions;
it is a test seam, not a claim that the installed compiler registers all names.

This changes names in the existing compilation pipeline. Per-module artifacts,
object reuse and stable runtime diagnostic file registration are separate work.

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
conclusion or a speedup claim. Compact display spans and component framing are
tracked separately in [#1671](https://github.com/wove-lang/wove/issues/1671).
