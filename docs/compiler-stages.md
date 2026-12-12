<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compiler stages

`make` produces the complete compiler at `build/wovec` through two internal tools:

| Artifact | Source selection | Purpose |
| --- | --- | --- |
| `build/stage-1/wovec` | Trusted seed's bootstrap mode | Build the next compiler; report its embedded version. |
| `build/stage-2/wovec` | Explicit `--define bootstrap` | Build the final compiler; report its embedded version. |
| `build/wovec` | Normal native selection, without the bootstrap flag | Complete build, check, format, test, inspect and help CLI. |

Conditional declaration groups select full command imports and their dispatch together,
before loading their Wove graph. The selected internal route still uses the same source
loader, full build semantic checks, emitter, native compiler, linker and publication
logic. Build does not become an unchecked operation. Shared test-expression and emission
support remains part of that pipeline; only the standalone test command and its runner
are excluded from the internal tools.

The predicate combines the existing bootstrap mode with the explicit bootstrap flag.
The trusted seed has an empty explicit Wove flag set and an active bootstrap mode.
Native builds select bootstrap only when requested; compiling Wove natively does not
implicitly select an internal compiler. Final generation deliberately omits that flag.

## Verification and CI

The pull-request **Zero** job runs `make stage-2`, validating the selected slim source
and both internal build tools. It does not run standalone `check` on an intermediate,
and does not claim to validate full-only command bodies.

The existing final-compiler **Test** jobs build `make all` before their CLI/utility/native
suites, so the complete CLI graph goes through the full build semantic checker.
The **Self-host** job also builds the final compiler and verifies full final/C3 generated
artifact parity. Its existing `tests/stage-2/self_host/check_only.py` then uses that final
compiler to check the complete live compiler graph through configured default/release
roots and explicit default/debug `stage-2/wovec.wove` roots. Those checks retain prior
products and verify that standalone checking publishes nothing. This existing final-job
coverage replaces Zero's former intermediate standalone check; no extra compiler build
is introduced solely for that coverage.

The discovery fixture retains the two internal stages' build success, complete generated
artifact comparisons, late import/cycle failures and full return-type refusal. It uses
the final compiler for standalone checking, and verifies that the internal tools reject
unsupported commands. Version fixtures cover all three artifacts and retain the real
intermediate version-invalidation controls. Self-host comparison covers the two full
generations; intentionally different slim/full graphs are not compared as equal.
