<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Both bridge origins preserve opaque locale item pointers at an immediate
null test. The Linux probe reads an error message through a nullable
`mblen` argument and releases the explicit locale. Darwin also exercises
the null-locale selection. The termios fixture reads a real slave name
before closing its master. Negative cases cover storage, opaque data used
as text, intervening calls and readers lacking a nullable immediate contract.
