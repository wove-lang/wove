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
python3 tests/stage-2/cli/native/check_native_header.py build/wovec runtime tests/stage-2/cli/native/stdlib run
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
row. Optional tab-separated platform names after the library restrict it to
those hosts (for example, `iconv` on `darwin`). The runner puts those libraries in the project build options without
passing them to header probes or compilation-only checks.

Fixture requirements name a finite set of macros. Clang evaluates their
presence and numeric target facts in generated enum probes, and the runner
decodes the resulting JSON. A marker `&NAME` asks Clang about the native
declaration under the same standard and feature flags. These observations
select portable test inputs; they do not audit a Wove bridge declaration.

Each host comparison builds and runs its original typed Wove fixture against
the native oracle. The runner does not parse C conditional blocks, preprocessor
macro listings, or LLVM IR function bodies. The old constant batching and
LLVM-based proof controls were retired with that inspection path.

Explicit `profile-cases.tsv` rows can append runtime outcomes, an execution mode,
and a JSON list of C standards. The standard list selects from the existing
contexts; it never replaces their native mode or feature flags. Mode `check`
checks trusted Wove declarations only, while `native-error` holds the normal
native build to the diagnostic contract in that row. This keeps unavailable
C23 declarations separate from logical Wove admission without adding probes.

An origin in `cases.tsv` with source `-` and flags `[]` can append two
tab-separated columns to limit its `optional.tsv` rows to one profile and
standard, for example `extensions` and `c17`. The profile must appear in
`header-profiles.tsv` or the group's `extra-profiles.tsv`. The standard must
be `c11`, `c17` or `c23`. The runner rejects unknown or incomplete pairs
before any native query. Omitting both columns keeps every optional context.
Field and explicit profile rows retain their own selection.

Optional declaration rows may append a JSON list of runtime outcomes after the
library-mode column. Those outcomes use the existing program runner only when
the declaration is available; absent declarations keep their admission control.

Optional mode `check-present` treats the diagnostic column as the expected Wove
rejection when the required native member exists. It skips the fixture when that
member is absent. This supports type and borrowing controls for optional APIs
without demanding that every target implement them. It reuses the same cached
native selection and ordinary diagnostic runner; all other optional modes retain
their existing present/absent behavior.
