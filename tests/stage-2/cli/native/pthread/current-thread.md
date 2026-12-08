<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native current-thread calls

The two name fixtures visibly preserve the different Darwin and Linux arities.
Independent C text drives expected ASCII, UTF-8, empty and over-limit results.
Each caller owns and reuses a byte buffer after the checked C-string call; the
native name must retain its copied value. Normal completion restores the original
name quietly. Early exit and embedded-NUL rejection retain an observable native
cleanup receipt, and the latter additionally requires unchanged pre-entry state.
All cleanup is fixture-owned native C; no Wove callback or owning lifecycle is added.

Darwin stack-size comparisons retain native `size_t` through canonical Size and
make no width, default-size or address assertion. Thread-ID comparisons read the
output only on success and assume neither a numeric ID nor post-exit persistence.
Linux priority comparisons reapply only the current native priority; invalid
priority and native privilege errors preserve status/errno and unchanged state.
Unsupported targets and hidden native declarations are separate source/native
controls, never counted as runtime qualification.
