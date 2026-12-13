<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Explicit bridge declarations forward a visible native type to its canonical
identity. Imports and renames stay private. The same stock native-interop runner
stages these cases outside the checkout; no extra type probe or C inspection is
introduced.

The native replays reuse the existing full-width size_t, record-values,
native-value-storage owner ledger, scoped-native-handles and init-bit fixtures.
Their native inputs are unchanged. Public forwards, private import renames,
local and cross-provider chains, and a bundled stddef overlay preserve original
argument/result ABI, native record fields/layout, intentional distinct owner
identities, destructor order/count, scoped pointer lenders and initialized
storage evidence. The two init-bit outcomes retain their existing original
native ledger and exact authored uninitialized-storage runtime boundary.

A borrowed descriptor additionally names a forwarded owner in its own contract;
its retained lender still rejects moving that owner. Custom same-C-spelled owner
mismatch, implicit owner copying and uninitialized owner access remain failures.
Private names are not re-exported. Unsupported references, cycles and forbidden
availability/lifecycle/borrow/init/pointer metadata reject at authored spans.
