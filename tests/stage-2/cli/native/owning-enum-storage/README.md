<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Owning enums in aggregate storage

Nine runtime fixtures use the same nominal enum through struct fields, fixed
arrays and heap slots. They cover field replacement, partial field/fixed-slot
moves, helper returns, nested/generic owners, heap replacement/removal, heap/fixed exchange returning the previous value, inactive
unit/scalar variants, early return and unextracted payloads. Heap storage with a
vacant slot must release only populated elements.

Each fixture has an independent native allocation ledger. The existing shared
probe pairs every descriptor/backing allocation and requires the exact declared
cleanup order, once each, including owners retained in a container after another
is extracted. Both ordinary runtime cases and ledgers run with O3, strict
warnings, AddressSanitizer and UndefinedBehaviorSanitizer.

Twelve diagnostic controls retain noncopyable field/payload/fixed/heap values,
nominal variant identity, named container/payload loans and moved-owner errors.
Standalone owning default allocation retains its existing rejection.
Two native controls preserve the exact vacant heap/fixed-slot traps.

Run `make test-native/owning-enum-storage/cases.tsv test-native-owning-enum-storage-ledgers`.
