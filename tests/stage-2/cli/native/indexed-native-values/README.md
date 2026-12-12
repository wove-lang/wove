<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Original indexed native output places

The unrelated user bridge covers builtin and native integer scalars, native long-double values and a complete native record with target-defined private alignment. Whole-local and named-field controls remain equivalent to fixed/owned indexed outputs. Native writes and untouched neighbor values protect original backing/offset/alignment; a side-effecting index protects once-only evaluation. The original complete `mbrtowc` equivalent bridge supplies fixed and heap native WChar controls.

Shared/immutable storage, distinct nominal aliases, overlapping loans and later-operand mutation remain rejected. Original bounds guards must run before the forbidden-entry observer. Existing native zero-initialized record slots retain their valid default value before the indexed write. Retained native aliases remain distinct: the existing named native-record source works, while indexed mutable native-record capture stays closed without its complete provenance proof. Source overwrite and movement keep their specific named-loan conflicts. This suite does not claim that broader retaining indexed-reference composition is complete; see #1357.
