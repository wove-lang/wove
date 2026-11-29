<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The cases exercise ordinary and optional user functions, equivalent project
and bundled locale getters, and both `cc --check` and `bin`. C11/C17/C23 use
the same checked-in native flags in both commands. Invalid fixed operands
leave the function present and preserve its actual Clang diagnostic, with
the Wove location pointing to the defining operand. Existing executable
and retained C entries are compared by identity, mode and bytes.

Cases cover absent names, noninteger types, nonconstant integer values,
pointer compatibility, native pointer typedefs, typed nulls, symbolic and
literal values, a later operand in one signature, and unselected or inactive
declarations. The locale wrapper changes only the selected native operand;
it delegates the function and ABI to the actual host header.

The 24-getter cases use the shared Clang recorder and assert exactly one
fixed-operand validation launch. An observed C17 Apple Clang run had:

| Bridge | Target queries | Declaration AST | Prototype text | Fixed batch | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ordinary, 24 getters | 1 | 0 | 0 | 1 | 2 |
| Optional, 24 getters | 1 | 1 | 1 | 1 | 4 |

The new validation cost stays at one frontend for the selected compilation
context rather than increasing with the getter count. The original
availability and prototype observations remain separate.
