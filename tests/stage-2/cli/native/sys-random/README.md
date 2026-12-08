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
The Linux follow-up exposes `getrandom` with canonical `Size`/`SignedSize`,
checked mutable bytes and native unsigned flag values. The native signed count
and errno are returned directly: there is no complete-read loop or 256-byte cap.

Its real Linux fixture uses only nonblocking requests: zero, 1, 32, 257 and a
larger fixture-owned view. Each independent native/Wove call may return a short
prefix or a native nonblocking/interruption error. Only returned successful
prefixes are observed, without byte equality, statistics or a nonzero/change
requirement. Requested interiors are unread after errors; outside canaries and
a known post-call write check preservation and storage reuse. Invalid flags
compare deterministic native status/errno. `GRND_RANDOM` is combined with
`GRND_NONBLOCK` only for a zero-byte request; optional `GRND_INSECURE` is checked
as a native constant without requesting insecure output or assuming kernel
support. No blocking, entropy-depletion or signal-timing experiment is used.

Both origins retain permission/count/high-bit controls. Darwin checks that the
Linux function and flags are absent; those are not Linux runtime evidence.
Actual Linux execution belongs to the existing native header CI. The provider
remains partial. See the [native getrandom contract](https://man7.org/linux/man-pages/man2/getrandom.2.html).
