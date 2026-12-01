<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Test compiler selection

General tests use `TEST_COMPILER`, whose Make default is the final release
`build/wovec`. Its prerequisite follows the normal seed → intermediate → release
build once per Make graph. A deliberate `TEST_COMPILER` override changes general
test subjects without changing the compiler bootstrap dependencies.

| Purpose | Compiler selection |
| --- | --- |
| Native CLI, language, runtime, ownership, bridge and bundled-provider tests | Shared final release default. Keep each tested program's flags and profiles. |
| Standalone hashing, JSON, argv, diagnostics and scalar/borrow/descriptor utilities | Public final `bin`, with the original C11 mode and target flags. |
| Project validation and command resolution | Ordinary Wove entries built by the final compiler; existing assertion functions and manifests are retained. |
| Byte and packed snapshot allocation failures | Public final `cc` with the original flags, then the existing native link with an intercepted runtime. |
| Source, supplied graphs, test inventories and standalone test-runner archive | Ordinary final-built source transport, preserving original protocols, native oracles and archive objects. |
| Python seed lowering and diagnostics in `test-stage-1` | Explicit Python seed subject. |
| `test-stage-1-blake2b` and `test-seed-cli-host-entry` | Explicit seed lowering; the latter retains the bootstrap-only status 17 separately from the native entry's status 0. |
| `test-seed-source-abi` | Python-seed function/record types and untyped record-storage canaries. Seed-owned declaration identities remain confined to this ABI subject. |
| `test-native-discovery` and `test-native-emission` | Explicit bootstrap/intermediate comparisons. |
| Version and self-host checks | Their explicitly named bootstrap, intermediate, self-hosted and release products. |
| Bootstrap C/runtime and embedded test-runtime assets required to build the compiler | Existing bootstrap recipes; these are build inputs, not general test subjects. |
| C-only and Python-only assertions | Their existing tools; no Wove compiler is selected. |

## Source transport and seed ABI

The general adapters under [issue #1423](https://github.com/wove-lang/wove/issues/1423)
use the final release compiler. Source record tables preserve every typed field,
logical sink bound and byte-output canary in ordinary Wove. Raw object padding is
not exposed by Wove; it remains part of the explicit seed ABI representation test.
That fixture retains the ten original C type assertions and raw storage canaries,
without retaining any general source or graph assertions on the seed.

Scanner tables are declared as owned storage under the existing
[fixed record-view boundary](https://github.com/wove-lang/wove/issues/1400).
Binary scalar literals are declared locally under the existing
[module-place boundary](https://github.com/wove-lang/wove/issues/1453);
ordinary static string views remain static. These fixtures add no type or loan support.

Bridge-validation and foreign-source inspection fixtures retired under
issue #1433 were removed by their owning change rather than ported to a new
compiler. Surviving Wove-source, structured Clang-fact, runtime and own-export
ABI assertions keep their coverage.
