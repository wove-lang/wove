<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Optional formatter layout contracts

Both layout options default to false. These fixtures own the new exact output
contracts; the existing formatter fixtures keep their original expectations.

`metadata.jsonc` covers `--metadata-lines`, profile inheritance, positive and
negative argv overrides, explicit false, idempotent file identity, invalid value
spans, and rejection outside `format`. `uses.jsonc` covers `--group-uses`, all
four option combinations, independent profile settings, and formatting after a
complete discovered caller refresh. The existing host runner stages and checks
each case, including complete bytes and preserved inputs on failure.

The TSV manifests reuse the source renderer probe and `check_streams.py` for
exact output, token/tree preservation, idempotence, and guarded short buffers.
Expected renderer bytes omit the installed command's terminal LF. The authored
Wove outputs cover nested/interleaved/trailing metadata, import order, group
boundaries, declaration containers, and opaque `use`-tagged metadata payloads.

Run `make test-native-fmt-metadata-lines` or `make test-native-fmt-group-uses` for
one option group. `make test-native-fmt` includes both and the original tests.
