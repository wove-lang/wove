<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The same stock bundled/project POSIX C17 aggregate uses the canonical stdio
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
