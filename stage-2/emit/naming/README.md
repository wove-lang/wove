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

This changes names in the existing compilation pipeline. Per-module artifacts,
object reuse and stable runtime diagnostic file registration are separate work.
