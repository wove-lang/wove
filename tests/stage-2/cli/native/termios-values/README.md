<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native terminal constants

This group checks 86 bundled `<termios.h>` constants. The core probe passes
each of the 67 core values through its declared native type to a C function
that evaluates the matching header expression. Each failed comparison has
a distinct exit status, avoiding the successful status 42.

| Family | Members | Wove identity |
| --- | --- | --- |
| Baud selectors | B50, B75, B110, B134, B150, B200, B300, B600, B1200, B1800, B2400, B4800, B19200, B38400 | Native Speed / speed_t |
| Input masks | IGNBRK, BRKINT, IGNPAR, PARMRK, INPCK, ISTRIP, INLCR, IGNCR, ICRNL, IXON, IXOFF, IXANY | Native TcFlag / tcflag_t |
| Output masks and vertical-tab delay selectors | OPOST, ONLCR, OCRNL, ONOCR, ONLRET, OFILL, OFDEL, VTDLY, VT0, VT1 | Native TcFlag / tcflag_t |
| X/Open output delays | NLDLY, NL0, NL1, CRDLY, CR0, CR1, CR2, CR3, TABDLY, TAB0, TAB1, TAB2, TAB3, BSDLY, BS0, BS1, FFDLY, FF0, FF1 | Native TcFlag / tcflag_t |
| Control masks and sizes | CSIZE, CS5, CS6, CS7, CS8, CSTOPB, CREAD, PARENB, PARODD, HUPCL, CLOCAL | Native TcFlag / tcflag_t |
| Local masks | ECHO, ECHOE, ECHOK, ECHONL, ICANON, IEXTEN, ISIG, NOFLSH, TOSTOP | Native TcFlag / tcflag_t |
| Control-character indices | VEOF, VEOL, VERASE, VINTR, VKILL, VMIN, VQUIT, VSTART, VSTOP, VSUSP, VTIME | i32 |

Keep zero selectors, aliased indices and every native flag bit. Baud selectors
are encodings rather than portable decimal rates. Character indices designate
`Termios.c_cc` slots rather than their stored `Cc` values. No terminal is opened
or changed here. The existing settings group covers initialized records,
indexed access, native terminal behavior and cleanup.

The installed compiler runs the core and type checks under POSIX C17.
The three negative fixtures pass a baud selector, flag or index to a
parameter from a different declared family. Each diagnostic identifies
the macro argument.

Under X/Open C17, Clang selects `delays.wove` when the entire delay family
is available. The fixture compares all 19 expressions using a renamed
`TcFlag`. Under POSIX C17, Linux builds each hidden delay name separately
and checks Clang's undeclared-identifier error for that name.

The combined terminal providers declare all 99 macro names in the
[LLVM member checklist](https://libc.llvm.org/headers/termios.html).
Extension baud rates, platform-only flags, `struct winsize` and the newer
`tcgetwinsize` and `tcsetwinsize` interface remain outside this group.
