<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The Linux POSIX profile hides `rlim64_t` unless large-file extensions are
enabled. Selecting an explicit 64-bit resource record, constant or function
can require that alias's scalar category for lowering. Those cases preserve
Clang's undeclared-name error and the exact trailing Wove tool diagnostic,
including the selected source span in the bundled header or the import.

Unused native declarations otherwise remain trusted. In particular, the
large-file `prlimit64-lfs-hidden` selection still passes `wovec check` because
its required aliases are visible and it emits no native call. The original
positive limit and priority fixtures retain their native runtime assertions.

The bundled C17 fixtures check the POSIX counter rejection on Darwin and
exercise the exposed counters in the extensions profile. The larger Darwin
I/O policy constant set runs only when the SDK exposes all its members.
