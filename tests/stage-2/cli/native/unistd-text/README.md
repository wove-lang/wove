<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Unistd text and buffer contracts

One C17 extension-profile executable per provider origin groups `readlink`,
`readlinkat`, `getcwd`, `getlogin`, `ttyname`, and `ttyname_r`. Each runs the
complete batch and an early-return route under ASan/UBSan. Setup owns one
private symlink directory, PTY pair and non-terminal descriptor. It never
changes the controlling terminal, process session or login state.

Independent native function pointers and actual header prototypes provide
the reference results. Calls preserve native lengths/status/errno and
check every guard byte outside the supplied capacity. Link output remains
raw and unterminated; native failures do not grant readable output text.
`getcwd` snapshots survive erasing all caller backing. Static-result copies
are checked after legitimate library calls can reuse static storage.
Native PTY success is required for the terminal calls; real login absence
is accepted and compared with C.

Constructor failure and early/normal scope exit prove cleanup with native
closed-descriptor checks. Separate original-runner controls reject a byte
view and an oversized extent for both raw link output and cwd snapshot
forms. Fatal probes acquire no fixture resources and use fixed Char backing.

The allocation control copies and releases the result of `getcwd(null, 0)`.
Darwin also passes an explicit capacity computed from that path. Linux
uses `get_current_dir_name`, which may select the environment's PWD spelling.
Each second allocation is released on scope exit.
