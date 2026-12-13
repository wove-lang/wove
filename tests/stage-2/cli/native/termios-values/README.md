<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native terminal constants

This group checks 86 added constants independently through bundled
`<termios.h>` and exact-key project `./user.h` providers. `probe.wove` passes
each of the 67 core values through its declared native type to a C function that evaluates
the matching header expression. Each failed comparison has a distinct exit
status, avoiding the successful status 42.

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

The shared installed-compiler runner retains C11/C17/C23 and all four feature
profiles, and compares real executables outside the source checkout. The three
negative fixtures pass each unchanged macro to a Wove function parameter from
a different declared family, checking Speed, TcFlag and index values at the
macro argument through both origins. Referenced native types remain explicitly
imported so the failure tests the parameter contract. The fixture selects each macro explicitly; an unsupported native
context must retain Clang's failure rather than substituting a common value.

The separate `delays.wove` uses a selectively renamed `TcFlag` and compares
all 19 X/Open delay expressions. Its `optional.tsv` requirements come from
Clang JSON facts, so it runs only when the selected native context exposes
the complete family. Darwin exposes it in all four feature profiles; the
inspected glibc 2.41 exposes it under X/Open and extension settings. Linux
ISO/POSIX C17 rows build a use of each missing macro through both providers and
require Clang's actual undeclared-identifier diagnostic. They do not replace
native failure with a Wove admission or library-specific availability check.

The combined terminal providers now declare all 99 macro names in the finite
LLVM checklist. This is a declaration inventory, not full header completeness.
Extension baud rates, platform-only flags, `struct winsize` and the newer
`tcgetwinsize`/`tcsetwinsize` interface remain outside this batch. The delay
selectors retain native encodings without promising device delay behavior.
No new native record, lifetime or compiler contract is introduced. See the [LLVM member checklist](https://libc.llvm.org/headers/termios.html).
