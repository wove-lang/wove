<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native scalar callable signatures

The Native CLI contracts retain the exact native alias in written and inferred
callables, compare direct and indirect results, and exercise an actual native
callback that checks its original pointer identity. The callback header is the
existing native function-reference fixture. The extended scalar case reuses the
existing long-double oracle without changing its native declarations.

Imported aliases and renamed native bindings share one checked signature.
Distinct native declarations with identical C spelling remain distinct inputs
and results. Inline record/fixed-array storage and a concrete generic function
preserve those signatures. The existing emission-facts helper verifies their
canonical identities; the existing callable key fixture injects a fingerprint
collision and checks exact specialization lookup using the native leaves.

Builds use strict warnings, O3, ASan and UBSan. Existing builtin callable,
ownership, callback-adapter and function-reference rejection suites remain the
controls for contracts outside this scalar slice. No native header inspection,
new prototype validator, wrapper or callable ABI is introduced.
