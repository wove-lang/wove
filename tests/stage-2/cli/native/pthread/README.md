<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Pthread query and identity fixtures

Identity uses canonical `<pthread.h>` `Thread` for the actual `pthread_t` and
compares `pthread_self` / raw `i32` `pthread_equal` through the bundled
function declarations. A separate Wove helper imports the same canonical alias
and returns it unchanged. No integer, pointer or byte surrogate is used.

The native fixture alone owns a peer's creation, guarded live interval and join.
Wove only receives a copy of the live ID and forwards it to the native equality
operation. Both self comparisons and both peer comparison orders must equal the
actual raw C results. Cleanup runs before the Wove fixture reports a comparison
failure. These private test controls add no installed thread-management API,
callback or ownership claim.

The C17 extensions profile exercises live thread identity under O3 with
ASan and UBSan. Four source controls protect builtin-argument rejection,
distinct native alias identity, the native identity return type and the
raw integer equality return type. The POSIX profile exercises hidden names.

Existing scalar query, concurrency, feature visibility, native-reference and
partial/early cleanup controls keep their existing sources and expectations.
The shared header runner links the fixture-owned native source and the native
pthread library using its public profile settings. No header compatibility
inspection, new runner or native type-shape test is added.

`name.wove` uses only the calling thread. Native setup captures its original
name, establishes a fixture-owned nonempty name and restores the original on
normal, early and failed returns. The minimum successful capacity comes from
actual native calls, not a platform limit. Controls compare status, errno and
successful terminated bytes, check both guards and verify post-call reuse;
unspecified failure-buffer contents are not compared. Source controls reject
readonly and non-Char buffers, and runtime controls reject both ordinary and
native high-bit oversize counts. Strict profiles retain Clang's unavailable
function diagnostic. The native setter is fixture setup, not an exposed Wove API.
