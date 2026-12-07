<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Numeric receiver formatter recipes

`cases.jsonc` owns the installed command inventory, flags, complete expected
streams, source bytes, publication identity and runtime results. The existing
`../../host_recipe.py` supplies only shared relocation, staging and host checks.
The source-edit fixtures under `tests/stage-2/receiver_edits/` supply the original
explicit, generic and unsupported programs without another language assertion
implementation in the runner.

Exact whole-file expectations are intentional formatter output contracts.
`short.wove` and `explicit.wove` preserve raw metadata, the hexadecimal literal,
operand order, mutable parameter access and generated caller lists. Both
directions build through the public compiler with the original jobs setting;
their Wove program observes arithmetic and conversion results and returns 42.
`bare.wove` supplies unwrapped unary receivers for the explicit direction.

| Recipe | Contract |
| --- | --- |
| short-profile-merge-and-runtime | Profile default, numeric/caller edit merge and native result |
| short-byte-and-inode-idempotence | Repeated short formatting preserves bytes and file identity |
| argv-preserve-overrides-explicit-profile | Argv preserve overrides the selected explicit profile |
| explicit-bare-unary-and-runtime | Bare unary receivers expand with exact conversion endpoints and native result |
| explicit-byte-and-inode-idempotence | Repeated explicit formatting preserves bytes and file identity |
| invalid-argv-policy-preserves-input | Invalid argv value, exact diagnostic and preserved inputs |
| invalid-profile-policy-preserves-input | Invalid profile enum, authored diagnostic span and preserved inputs |
| unavailable-native-check-preserves-input | Missing native tool rejects the requested rewrite without publication |
| explicit-selection-preserves-input | Partial selection rejects the requested rewrite without publication |
| unproved-later-generic-preserves-all-files | A later unavailable generic span discards earlier staged edits and preserves both dirty source files |
| unsupported-receivers-and-shapes-remain-identical | Nonnumeric receivers, computed operands and complete chains keep their spelling under either policy |

All failure and no-change cases retain complete source/configuration snapshots,
including inode identity and modification time, through the shared runner.
