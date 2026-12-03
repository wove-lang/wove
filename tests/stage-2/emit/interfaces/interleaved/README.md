<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Interleaved module layouts

The provider defines `Box<T>` and the consumer defines `Leaf`, then instantiates
`Box<Leaf>`. The concrete box belongs to the provider while its complete by-value
payload belongs to the consumer. The consumer also needs the complete box.

Whole-owner-header includes in both directions would create an artificial
include cycle even though this Wove import graph is acyclic and its value
layouts are valid. This is a small control for selective complete-layout
dependencies. The executable returns 42 without output.
