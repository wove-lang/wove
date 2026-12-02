<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Compact shared value borrows

`structure.wove` compares compact and canonical semantic trees for complete
field paths, indexes, indexed field projections, repeated postfix steps,
adjacent parenthesized projections and view/helper expressions. It reuses
the shared type suite's row-capacity, node-link, source-span and raw formatter
checks. Metadata, strings and native declaration payloads remain opaque.

The `compact-*` counterparts in `../cli/native/indexed-field-loans/` keep the
canonical cases beside them. They cover named views, nested owning fields,
renamed imports, generics, once-only indexes and temporary fixed-array helpers,
return provenance, bounds, move/mutation conflicts and exact field types.
The allocation ledgers reuse independent probes to check original backing,
evaluation counts and recursive cleanup. Native success cases use strict O3
warnings with ASan/UBSan; negative cases retain exact diagnostic facts and
source offsets mapped only across the removed wrapper bytes.

`tests/stage-1/shared_borrow/places.wove` exercises the supported Seed places,
and its tree manifest checks canonical parse parity without a new test mode.
