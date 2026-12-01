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
| Python seed lowering and diagnostics in `test-stage-1` | Explicit Python seed subject. |
| `test-stage-1-blake2b` and `test-seed-cli-host-entry` | Explicit seed lowering; the latter retains the bootstrap-only status 17 separately from the native entry's status 0. |
| `test-native-discovery` and `test-native-emission` | Explicit bootstrap/intermediate comparisons. |
| Version and self-host checks | Their explicitly named bootstrap, intermediate, self-hosted and release products. |
| Bootstrap C/runtime and embedded test-runtime assets required to build the compiler | Existing bootstrap recipes; these are build inputs, not general test subjects. |
| C-only and Python-only assertions | Their existing tools; no Wove compiler is selected. |

## Remaining transport conversions

The shared default and ordinary utility entries are the first part of
[issue #1423](https://github.com/wove-lang/wove/issues/1423). The following
general-test adapters still need their own atomic conversion; their existing
generation paths are outstanding migration work, not stage-specific exceptions:

- The supplied source/graph protocol and standalone test-runner archive.
- The Clang JSON/template fixture's C argument/file transport.
- Blake2b's shared Make wiring and retirement of its old C transport.
- Byte and packed snapshot allocation-interposer tests, which need the public
  `cc` flag-admission prerequisite while retaining their C/runtime assertions.

Bridge-validation and foreign-source inspection fixtures being retired under
issue #1433 are removed by their owning change rather than ported to a new
compiler. Surviving Wove-source, structured Clang-fact, runtime and own-export
ABI assertions keep their coverage.
