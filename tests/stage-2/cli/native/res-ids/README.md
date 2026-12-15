<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native real, effective and saved IDs

Both bridge origins call the exact getresuid/getresgid APIs using canonical
unistd Uid/Gid and three separately mutable scalar slots. A native snapshot in
the same process captures each real, effective and saved value independently.
Each successful output starts with a native-derived different value, so zero
or equal IDs cannot hide missed writes. Tests do not change credentials or
assume that any IDs are equal. Native status/errno remain unchanged; failed
outputs are not read, including while preparing initial sentinel values.

An earlier direct user-bridge preflight proved all six native scalar writes in
C11/C17/C23 before these provider bindings were added. Independent declaration
probes cover every standard/profile; combined runtime prerequisites enable no
features. Darwin selection failures retain the requested name and source span.

Linux hidden profiles retain the actual first native failure, its precise
missing function or native ID type and complete source/argv packet with LF.
Every standard and both origins use the existing native-error reader.
