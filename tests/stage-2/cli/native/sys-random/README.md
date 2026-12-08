<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Checked entropy output

Both origins call the native `getentropy` declared by `sys/random.h`, using
canonical `unistd.Size` and the existing writable byte/count contract.
Independent native calls supply status and errno for zero, ordinary, 256-byte
and valid-buffer 257-byte requests. Prefix/suffix canaries stay outside the
requested region, and a known post-call write proves storage reuse.

Random outputs are never compared or required to change. Unspecified failure
contents are unread. Source and runtime controls separately reject a shared
output loan and descriptor/count overflow, including the native size_t high bit.
The provider deliberately leaves other sys/random members outside this slice.
