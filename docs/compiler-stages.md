<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compiler stages

`make` produces the release compiler at `build/wovec` through two intermediate stages:

| Artifact | Source selection | Purpose |
| --- | --- | --- |
| `build/stage-1/wovec` | Trusted seed's bootstrap mode | Build the next compiler; report its embedded version. |
| `build/stage-2/wovec` | Normal native selection, without the bootstrap flag | Complete CLI in the intermediate build profile; build the release compiler. |
| `build/wovec` | Normal native selection, without the bootstrap flag | Complete build, check, format, test, inspect and help CLI. |

Conditional declaration groups select full command imports and their dispatch together,
before loading their Wove graph. The selected internal route still uses the same source
loader, full build semantic checks, emitter, native compiler, linker and publication
logic. Build does not become an unchecked operation. Shared test-expression and emission
support remains part of that pipeline; only the standalone test command and its runner
are excluded from the slim Stage 1 tool.

The predicate combines the existing bootstrap mode with the explicit bootstrap flag.
The trusted seed has an empty explicit Wove flag set and an active bootstrap mode.
Native builds select bootstrap only when requested; compiling Wove natively does not
implicitly select an internal compiler. Both Stage 2 and final generation deliberately omit that flag.

## Selecting Clang

Set `CLANG` to a single executable, for example `make CLANG=/path/to/clang`.
A wrapper must preserve Clang’s option semantics and select the same target
whether or not Wove supplies private include directories or the source directory
used as a fallback by `check`.

For `build` and `check`, Wove can omit those directories when asking Clang
which target it will use. User options keep their original order. Search paths,
response files, configuration files, sysroots, unknown options and incomplete
option operands cause Wove to use the full context for that query. Native
header and capability probes, compilation and linking keep their full context.

Wove can reuse target information within a command. Creating or replacing
entries directly in the working directory invalidates it. Outputs in a stable
child directory can share it. Native AST observations remain specific to the
generated source and its context.

## Verification and CI

The pull-request **Zero** job runs `make stage-2`, building the slim Stage 1 tool
and the full Stage 2 compiler. It then runs `build/stage-2/wovec check` with the
normal project profile, checking the complete CLI source graph, including commands
excluded from Stage 1. No bootstrap flag is passed to that check.

The existing final-compiler **Test** jobs build `make all` before their CLI/utility/native
suites, so the complete CLI graph also goes through the full build semantic checker.
The **Self-host** job builds the final compiler and verifies full final/C3 generated
artifact parity. Its existing `tests/stage-2/self_host/check_only.py` then uses that final
compiler to check the complete live compiler graph through configured default/release
roots and explicit default/debug `stage-2/wovec.wove` roots. Those checks retain prior
products and verify that standalone checking publishes nothing.

The discovery fixture retains Stage 1 and Stage 2 build success, complete generated
artifact comparisons, late import/cycle failures and full return-type refusal. It uses
both Stage 2 and the final compiler for standalone checking, and verifies that the
slim Stage 1 tool rejects unsupported commands. Version fixtures cover all three
artifacts and retain the real intermediate version-invalidation controls. Self-host
comparison covers the two full release generations; intentionally different slim/full
graphs are not compared as equal.
