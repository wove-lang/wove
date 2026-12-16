<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The bundled POSIX C17 aggregate uses the canonical stdio
File owner and existing borrowed calls for explicit stream locks and unlocked
byte I/O. The macro invocation marker protects portable operand evaluation when
the header supplies a function-like macro instead of a function. Native Clang
compilation owns that distinction; the fixture never inspects the header.

A recursive acquisition uses flockfile plus a successful same-thread
ftrylockfile. A joined C oracle thread uses only nonblocking acquisition to
prove contention, the remaining level after one unlock, and availability after
the matching final unlock. The thread retains no pointer beyond its native
call. All acquired levels reach one explicit release epilogue, including the
early-work path; lexical File cleanup is observed through its saved descriptor
before it can be reused. No native lock guard or retained Wove pointer is added.

Locked byte writes and reads distinguish NUL, high unsigned-byte conversion and
EOF, mix ordinary internally locked stdio with the recursive lock, obey update
stream positioning, and compare native EOF/errno/stream indicators with an
independent locked empty stream. The ordinary Wove character argument must evaluate once even for a macro
invocation. Stream arguments use direct named File borrows. ASan/UBSan and strict warnings stay
enabled. Every native unlock has a matching acquisition by its owning thread.

The same stdio header group covers [descriptor adoption](FDOPEN.md) through
`fdopen`, with the existing canonical File owner and public native-consumer ABI.

The original optional `fileno_unlocked`, `feof_unlocked`, `ferror_unlocked` and
`clearerr_unlocked` use canonical File borrows and actual macro/function names.
Darwin selects its four native macros together; Linux selects the available
native declaration. C17 extensions enable the available operations. POSIX on Darwin
and strict ISO on Linux exercise unavailable declarations.

The state fixture creates independent private read-only streams. It compares raw
native descriptors/indicators and reference positions through EOF, a native
read-only output error, immediate clearing, and valid input after rewind. It
never closes a stream-owned descriptor independently. Both locks reach a shared
release epilogue on normal and early work; the joined second-thread observer
checks held/released state. A scalar descriptor remains live across consuming
File closure, and final observations require both owners to close their streams.
Null and moved-owner cases retain their intended reasons and authored primaries.


Optional actual `fflush_unlocked` retains the ordinary nullable File borrow:
explicit null flushes all output streams and creates no owner or loan. The
ordinary and unlocked fixtures hold four private buffered output owners. A
stream-specific call publishes only its target while unrelated bytes remain
buffered; later explicit null must publish all four before closure. The native
null control runs on empty streams before test output is seeded, so it cannot
satisfy the subsequent publication assertions accidentally. Native status/errno,
subsequent stream reuse, native absence, consumed-owner
rejection, joined-thread lock release, and normal/early cleanup are preserved.
The all-stream test runs without concurrent writers; synchronization remains
the caller's obligation.

The Linux extensions case requires a libc declaring `__fsetlocking` in
`<stdio_ext.h>`. It queries the locking policy without changing it and checks
access, buffering, discard and read/write direction on one private update
stream. The existing `File` owner closes it on every return.
