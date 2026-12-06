<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Checked integer operations

The bundled and project bridges bind the real native header with independent
result, left and right type parameters. The shared probe compares each Wove
result and overflow Boolean with an independent C call through that header.
It covers mixed signed/unsigned operands, narrowing overflow, wide cancellation,
subtraction, multiplication, native `Long` output and the header's version.
The oracle has no mutable static state and does not implement arithmetic itself.

The stock header runner expands both origins over C11/C17/C23 and the existing
ISO, POSIX, XOpen and extension profiles. Additional C23 rows cover both origins
under ASan/UBSan, a readonly result rejection and the trust boundary: Boolean
result storage is admitted by the authored Wove signature, then rejected by
Clang as an invalid native checked-integer argument. Native failures require the
specific Boolean checked-arithmetic diagnostic and the complete tool-failure
frame, independently of generated unit filenames.

There are 32 declared contexts per platform and 26 program invocations. Linux
rows are CI expectations; local Darwin results do not establish Linux runtime
availability. Native mode and feature flags come from the normal project profile.
No compatibility probe, macro audit, replacement header or arithmetic fallback
is added to the compiler.
