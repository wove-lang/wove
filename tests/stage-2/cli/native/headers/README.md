<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Header groups and their execution modes are registered in `targets.tsv`.
The public `test-native-HEADER` targets schedule four header shards through
Make. `test-stage-2-interop` uses the same targets locally and in CI.
Make's job limit controls concurrency; the compiler and runtime object remain
shared prerequisites and are built once.

Each C standard and exact feature-flag tuple belongs to one shard. Both provider
origins, derived cases and all runtime outcomes stay together, so cached native
macro/declaration queries do not repeat frontend work. Labels with identical flags
retain the same owner. Profile-major assignment spreads each profile's three
standards across workers; each shard retains the original relative case order.

The standalone runner still checks a complete header without shard arguments:

```sh
python3 tests/stage-2/cli/native/check_native_header.py build/stage-2/wovec runtime tests/stage-2/cli/native/stdlib run
```

Append `INDEX COUNT` to select one shard. For a matched one-worker-per-header
scheduling control, use `make -j4 NATIVE_HEADER_SHARDS=0 test-stage-2-interop`.
The default shard list is `0 1 2 3`; both forms retain the full workload and
the same global Make budget.

`make test-stage-2-header-shards` compares the actual case expansion and expected
outcomes from every registered fixture. It checks both platform branches,
present/absent macro controls, the four-shard union, standalone order and exact
native-query counts, including profile aliases with identical flags.

A header fixture may supply `ldlibs.tsv` with one native linker library per
row. The runner puts those libraries in the project build options without
passing them to header probes or compilation-only checks.

Optional macro markers accept bare function-like names and legacy spellings
with parameter lists. A marker `&NAME` probes the native declaration itself
under the same C mode and flags, for functions without a macro contract.
