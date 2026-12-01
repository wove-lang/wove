<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The strict Linux ISO profile hides the `pid_t` alias required to classify the
declared result of `tcgetsid`. Both the unused selection and the deliberately
wrong descriptor call therefore retain Clang's alias error and the exact
trailing Wove tool span. Visible-alias profiles retain the original Wove
argument-type errors and successful check-only selections.

The optional native session fixture still checks successfully when its
preceding oracle includes expose the alias, even if `tcgetsid` is hidden.
Its native declaration remains trusted. All fixtures, feature flags, native
oracles and runtime expectations remain unchanged.
