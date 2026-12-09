<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Readonly diagnostic access after native initialization

The project bridge explicitly permits an exact shared storage loan after an initializer completes. Its native oracle checks payload address and contents, unchanged return values, single evaluation, failed retries followed by success, moves, finite nonzero success statuses, always-active initialization and cleanup counts. Never-attempted and failed objects must not reach the native destructor. Nullable readers use both metadata orders and the original typed null.

The runtime failures keep unattempted diagnostic access, ordinary inactive reads/writes/consumption after a successful diagnostic read, and double initialization separate. A native marker makes accidental entry into the unattempted consumer visible. Static controls protect canonical owner identity, moved/consumed values, overlapping mutable loans, explicit null eligibility and the fixed shared-storage-only pragma boundary.

The actual `regcomp` failure followed by `regerror` with its original `regex_t` pointer is an independent regression using the complete real API arguments. No regex provider rollout, native field access or wrapper contract is introduced. All executable controls use strict C17, optimization and ASan/UBSan through the stock native runner.
