<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native terminal constants

This group checks 57 newly exposed constants independently through bundled
`<termios.h>` and exact-key project `./user.h` providers. `probe.wove` passes
each value through its declared native type to a C function that evaluates
the matching header expression. Each failed comparison has a distinct exit
status, avoiding the successful status 42.

| Family | Members | Wove identity |
| --- | --- | --- |
| Baud selectors | B50, B75, B110, B134, B150, B200, B300, B600, B1200, B1800, B2400, B4800, B19200, B38400 | Native Speed / speed_t |
| Input masks | IGNBRK, BRKINT, IGNPAR, PARMRK, INPCK, ISTRIP, INLCR, IGNCR, ICRNL, IXON, IXOFF | Native TcFlag / tcflag_t |
| Output mask | OPOST | Native TcFlag / tcflag_t |
| Control masks and sizes | CSIZE, CS5, CS6, CS7, CS8, CSTOPB, CREAD, PARENB, PARODD, HUPCL, CLOCAL | Native TcFlag / tcflag_t |
| Local masks | ECHO, ECHOE, ECHOK, ECHONL, ICANON, IEXTEN, ISIG, NOFLSH, TOSTOP | Native TcFlag / tcflag_t |
| Control-character indices | VEOF, VEOL, VERASE, VINTR, VKILL, VMIN, VQUIT, VSTART, VSTOP, VSUSP, VTIME | i32 |

Keep zero selectors, aliased indices and every native flag bit. Baud selectors
are encodings rather than portable decimal rates. Character indices designate
`Termios.c_cc` slots rather than their stored `Cc` values. No terminal is opened
or changed here. The existing settings group covers initialized records,
indexed access, native terminal behavior and cleanup.

The shared installed-compiler runner retains C11/C17/C23 and all four feature
profiles, and compares real executables outside the source checkout. The three
negative fixtures reject interchanging Speed, TcFlag and index values through
both origins. The fixture selects each macro explicitly; an unsupported native
context must retain Clang's failure rather than substituting a common value.

Additional output-delay selectors, extension baud rates and platform-only flags
remain outside this finite batch. No new native record, lifetime or compiler
contract is introduced. See the [LLVM member checklist](https://libc.llvm.org/headers/termios.html).
