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

A fixture can opt consecutive positive scalar comparisons into shared native
builds using `constant-batches.tsv`: original source, batch template, selected
C oracle function, and a JSON list of all member-specific C oracle functions.
Templates expand lines containing `BATCH_MEMBER`, `BATCH_ORACLE` or
`BATCH_FUNCTION` once per member. The shared C oracle retains its common
declarations and assertions; each explicit `#ifdef TEST_MEMBER` block is copied
with distinct function names for every member. Keep typed comparison families
in separate templates and preserve the original comparison in each function.

Groups stay within one provider, header, standard, exact flag tuple and source.
Diagnostic, runtime and selection cases end a group and run individually.
Each batch must build and link successfully, then the original full-runtime
`-O2 -S -emit-llvm` invocation must prove an exact `ret i32 42` for every member
function and the aggregate entry. Build failures, missing functions,
nonconstant bodies or wrong results fall back to the original individual
checks, including their diagnostic spans. No producer object is reused.

`make test-native-constant-batches` covers native build/link rejection,
nonconstant and wrong members, aggregate-only false positives, runtime macro
context and optimization-sensitive constant predicates. The inventory check
also compares batched and individual logical cases, order and cached queries.

Control inputs live under `constant-controls/`: `members.tsv` declares native
members, `native.tsv` supplies flags and admission/fallback expectations,
`planning.tsv` describes grouping boundaries, and `proofs.tsv` names the C
fixtures, requested functions and LLVM results. Proof flags expand `{runtime}`
to the selected runtime directory. The proof matcher uses the compiler's
function-role/Base62-ordinal/name separator, so an unrelated source-name suffix
cannot satisfy a missing member. The manifest includes a collision rejection
and valid Base62/extended-prefix cases.
