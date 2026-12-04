<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# POSIX and X/Open feature constants

One installed C17 extension-profile executable per provider origin compares
the entire available feature/version catalog with native C. Separate arrays
preserve native int, long and byte parameter types. C `_Generic` assertions
check each macro's actual type before its value enters the reference array.
The Wove bridge uses existing i32, canonical Long and u8 contracts, with
ordinary target selection where Darwin and glibc give the same name different
types. No capability value is substituted or normalized to a boolean.

The fixture supports both qualified Darwin architectures and glibc aarch64
and x86-64. Typed vectors include every macro available in that target's
extension profile; ABI-specific V7 declarations follow the actual architecture.
Both bundled and equivalent project bridges use the same metadata. Address
and undefined behavior sanitizers exercise the runtime comparisons.

Target-specific and profile-specific absence cases preserve Clang's native
failure when an optional constant is used. Importing an unused optional
constant continues to follow the existing contract. Twelve checklist names
are absent from all inspected SDK contexts and remain explicitly omitted in
the provider documentation.
