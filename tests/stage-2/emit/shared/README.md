<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Shared emission fixtures

The catalog driver imports the combined-C writer controls, naming writer, retained-facts,
and canonical-key entrypoints. The ownership driver imports the original module
ownership and interface-member entrypoints. Each invocation selects one entrypoint
through the manifest's `WOVE_EMISSION_FIXTURE` environment value and forwards the
original argument array unchanged. Missing or unknown selections return 64.
Assertions remain in their original Wove fixtures. Every case runs in a fresh
process with its own workspace; producers share no mutable case state.

Make builds three explicit producers:

| Producer | Profile | Consumers |
| --- | --- | --- |
| Catalog | Repository `wovec.jsonc`, `--jobs 1` | Catalog and naming cases |
| Ownership | `ownership.jsonc` (`jobs: 1`, default `-O1`) | Module ownership and interface members |
| Sanitized ownership | Same profile, `-O3 -fsanitize=address,undefined -fno-omit-frame-pointer` | Original sanitized ownership and member cases |

Each producer owns a private build directory and profile. Dependencies include
both dispatcher files, all six imported fixture entrypoints, the selected
profile, compiler sources and runtime inputs. Consumers receive the producer
paths explicitly using the native runner's `--value`; no file-existence cache is
used. Only the matching helper build and its build-status check are skipped.
The original case names, assertions, operands, diagnostic checks and sanitizer
executions remain in their existing manifests. Smaller independent fixtures,
including the standalone naming control and its short-buffer assertion, continue
to build and execute independently.

Running an original manifest directly without `--value` still builds its original
standalone helper. For example:

```sh
python3 tests/support/native/run.py "$compiler" tests/stage-2/emit/interfaces/cases.jsonc
```

The [catalog retirement inventory](../../../audit/unused-emission-catalog.md) maps
retired alternative-body and declaration-registry assertions to retained live
combined-C, module, naming and native controls. The catalog driver and manifest
keep their names because they still share these producers.
