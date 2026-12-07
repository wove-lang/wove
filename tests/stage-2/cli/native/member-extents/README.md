<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native inline member extents

`([] Element (c-count))` uses the original native member's count only when a
checked projection is lowered. Required and optional members use the same path.
The fixtures retain the existing immediate-access, mutability, exact element,
whole-object copy, bounds and loan rules; no descriptor can escape.

The native storage oracle checks two differently sized arrays and neighboring
scalar fields. Strict C11/C17/C23 runs use different native byte capacities,
without a declared count macro. Both imported aliases and an unselected private
element type retain their defining native identity. An unused absent optional
member succeeds; a present optional member succeeds when used; a used absent
member fails ordinary Clang compilation. Source-only checking accepts the latter.

`boundary.wove` compiles a shared-reference function and constructs no native
record. Full-u32 counts compile under all three C standards, including counts
above `INT_MAX`. Zero and over-u32 counts must report the direct native count
assertion; the zero-array declaration may also produce Clang's standard-mode
diagnostic. A flexible member fails native `sizeof` computability. These tests
do not allocate giant objects or compare a bridge declaration with a C header.

The existing named/literal extent and bundled `Termios`/`NCCS` fixtures remain
separate regression authorities. No native scalar classifier, probe, cache,
runtime helper or alternate count route is introduced.
