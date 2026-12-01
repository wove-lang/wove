<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native dependency recovery

The 37 cases use the existing native CLI harness: 14 programs in JSON and
human check modes, eight independently checked fail-fast `cc`/`bin`
controls, and a portable nested-dependency native program returning 42.

Linux cases select actual locale declarations in ISO and POSIX profiles.
They cover error 71, moved-owner error 39, loan error 24, valid uses, and
independent errors while a sibling still requires the same provider.
Equivalent project bridges retain their reached Wove module and must keep
their private type links. Portable project cases require two nested native
type dependencies and cover the same diagnostic classes and native success.

Expectations were frozen with the unfixed compiler from actual master
`452f359a`. The failing bundled cases already produced the intended complete
diagnostic before an internal recovery trap. Their expected streams retain
that diagnostic, including every ownership location, related note and help
line. No existing negative oracle changes.

A provider without a surviving tree must not replay its saved private row
indices. A provider retained by a valid sibling or reached project module
still needs the ordinary checked links. The tests preserve this distinction
without changing native type admission or bridge capabilities.
