<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Optional owned-array fields

`cases.tsv` uses the ordinary public native CLI runner. It checks u8 and
imported nominal Row payloads, absence versus present-empty arrays, local,
field and whole-holder transfers, nested siblings, restored availability,
explicit initialization of an unfilled slot, and original unwrap trap spans.
Its rejection cases retain full JSON ownership context and exact source spans.

`native-element` is a runtime control for the now-supported native pointer
element shape. Its portable resource ledger checks a vacant slot, an
initialized null, optional-field and whole-holder moves, unwrap transfer and
exactly-once destruction after return. It replaces the former declaration-only
rejection for this shape.

`tracked.tsv` uses `tests/support/ownership/check.py`. The runner asks the
public `cc` command for retained C, compiles the runtime with the existing
tracked allocator, and links an independent C ledger using
`tests/support/array_order_tracking.h`. Each invocation freezes its fixture, runtime and allocator-header inputs.
Each case retains commands, raw streams, emitted C, objects and its executable
under a unique run directory inside the selected build path.
The ledgers cover reverse nested cleanup, early return, partial moves,
returning a field while retiring its sibling, disjoint sibling loans, and
RHS-first replacement with exactly one RHS evaluation. No compiler fixture
harness is required.

Run the cases with an existing compiler:

```sh
python3 tests/stage-2/cli/native/check.py /path/to/wovec tests/stage-2/cli/native/optional-array-fields/cases.tsv
python3 tests/support/ownership/check.py /path/to/wovec tests/stage-2/cli/native/optional-array-fields/tracked.tsv /path/to/ledger-build
```

`WOVE_TEST_CLANG` selects the native compiler and `WOVE_TEST_CFLAGS` supplies
its flags, including ASan/UBSan when desired. Make includes the public cases
in its native interop group and exposes the focused
`test-native-optional-array-fields-ledgers` target.
