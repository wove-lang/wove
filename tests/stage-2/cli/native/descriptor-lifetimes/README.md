<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Descriptor lifetime baseline

These cases capture the current #1199 gap before the proposed
[borrowed-descriptor contract](../../../../../stage-2/c/borrowed-descriptors.md)
is implemented. The providers deliberately use ordinary native aliases, which
do not carry the owner's loan. `baseline.tsv` has no automatic suite marker.
Its accepted unsafe cases are limitation evidence, not the desired language rule.

Run the existing shared native runner from the repository root with a compiler
built from the recorded source tree:

```sh
python3 tests/stage-2/cli/native/check.py "$compiler" tests/stage-2/cli/native/descriptor-lifetimes/baseline.tsv
```

| Case | Current operation | Expected current result | Desired enforced result |
| --- | --- | --- | --- |
| `project-safe` | Build and execute zero-result, copies/helper forwarding within the owner's scope, and lexical cleanup controls. | Exit 42. | Remains valid with presence and provenance. |
| `project-escape` | Check only; return copied/forwarded integer bits after local owner destruction. | Accepted. | Reject the local-owner escape. |
| `project-drop` | Check only; read the descriptor after an explicit owner drop. | Accepted. | Reject the conflicting owner drop. |
| `locale-safe` | Build and execute unknown-property zero-result and classification controls with an unchanged live explicit C Locale. | Exit 42. | Remains valid with presence and owner checks. |
| `locale-escape` | Check only; return `wctype_l`'s integer result after local Locale destruction. | Accepted. | Reject the local-owner escape. |

The three unsafe cases use `cc --check`; no executable is requested or run.
The two positive executions are ABI and in-scope behavior evidence. They do
not prove that the current checker enforces descriptor lifetime. The explicit
integer-zero fallback in the old-style escape controls must be replaced with
the proposed absence form before using them as isolated future escape tests;
otherwise a construction error could hide a missing lifetime rejection.
The positive zero-result tests use native typedef comparisons; their future
Wove forms must use the proposed optional presence operations.

Flags and expected exits are external data in `wovec.jsonc` and `baseline.tsv`.
The C oracle's descriptor is a `uintptr_t` address into a malloc-owned resource,
so its safe use depends on the same generic owner relationship as the real
integer-carried locale example. No ambient locale mutation or invalid native
use is executed. Existing provider bindings remain disabled.

The deterministic `"C"` Locale can use static tables; its accepted escape
demonstrates missing provenance, not a reproduced dangling-pointer fault for
that locale. The project case supplies genuinely heap-owned backing while
retaining the same check-only restriction for invalid lifetime use.
