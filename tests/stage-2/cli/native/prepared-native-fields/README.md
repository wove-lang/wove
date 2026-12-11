<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Borrowed native field preparation

The fixture-owned bridge declares an exact scoped byte cursor and a managed
native struct with one explicitly selected direct pointer field. The native
initializer compares that field with the original heap-backed source address,
without a native pointer factory or setter. Its destructor reads source bytes
and checks the original object address and exactly-once cleanup. Strict C17,
optimization and ASan/UBSan apply to executable cases.

Execution covers original one-past and null-backed pointers, imported owner and
cursor aliases, once-only RHS input, failed initialization and retry, whole local
moves, replacement cleanup, and allocation-site recurrence after real cleanup.
Unprepared owners retain their ordinary native calls. Separate runtime failures
prove preparation does not grant diagnostic access or active-state writes, and
that the RHS completes before the destination guard, including a prior RHS trap.
The runtime byte-span ABI control independently preserves a failed attempt's
native tail report, original address and lifecycle evidence.

The `active`, `rhs-bounds`, `never-attempted` and guarded-consumer runtime
refusal runs deliberately terminate before lexical owner cleanup. Only those
runs set `LSAN_OPTIONS=leak_check_at_exit=0`,
preventing an exit-time leak report from obscuring their exact runtime trap.
ASan/UBSan instrumentation and inherited options remain enabled, and every normal
owning run retains ordinary leak detection and exactly-once cleanup assertions.

Focused refusals keep the exact authored primary, public message, error code,
namespace and LF framing; ownership reasons and exact types remain checked when
present. They protect accumulated source restrictions after overwrite, null,
initialization, moves, branches and loops; reverse cleanup and shorter source
lifetimes; consumed targets after RHS evaluation; and still-live resources at a
recurrent allocation site. They also keep helper, alias, consuming, mixed-call,
return/container, pointer read/address and unmarked-field edges closed. The
return/container declaration controls preserve their existing earlier boundary;
they do not claim new transport support. Null-only and invalidated preparation
remain restrictive. Declaration controls cover malformed, repeated, missing,
unmanaged, array, unmarked and non-pointer field opt-ins.

The generic `fixture_query` keeps its full raw native signature. Its guarded
prepared read checks the original field against separately supplied source bytes
and bounds. The executable controls cover copied and joined constructed cursors,
whole-owner moves, constant import aliases, nullable owner absence, retries,
completed failed/active diagnostics and exactly-once cleanup. A successful
prepared read leaves the ordinary diagnostic completion gate closed. Equal
native values under a different declaration, dynamic/mutable/literal/shadowed
selectors and null/nullable members retain the original gate; a constructed
null-backed cursor reaches the separate nonnull member guard. No test infers
native read bounds or termination from the constructor witness.
