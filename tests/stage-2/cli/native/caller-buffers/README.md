<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native caller character buffers

Both bundled and project bridges call ctermid with actual L_ctermid storage and if_indextoname with actual IF_NAMESIZE storage. Exact and larger buffers, native statuses/errno, suffix guards, copies after backing erase and normal/early cleanup are observed. A generic helper distinguishes a present empty string from a null result. Native controls use typed function pointers without a signature audit. Only C17 POSIX executes these focused cases; ctermid also accepts explicit null and copies its native static result before later reuse. if_indextoname still rejects null input. Native interface-table storage used by the oracle is released immediately. No terminal or interface configuration is changed.
