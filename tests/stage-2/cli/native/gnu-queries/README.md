<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# GNU process-local queries

Each API is independently probed for native declaration and linking and has its
own runtime row through bundled and project providers. gettid returns canonical
Pid and is compared to the native result on both the caller and a joined worker
thread. No PID equality or inequality is assumed; the test never substitutes a
process-ID query. The pthread harness is fixture-only.

group_member receives native real/effective GIDs from the same process, querying
the latter only when distinct. Raw native int and errno are compared without
membership assumptions or environment changes. No credentials are changed.
Darwin selection failures retain the requested name, reason and authored span.
