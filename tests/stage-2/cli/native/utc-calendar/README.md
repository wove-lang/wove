<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Native UTC calendar normalization

The actual timegm call mutates canonical Calendar storage and returns canonical
Time with no retained loan. Each bundled/project runtime checks a UTC leap day,
rollover normalization and the valid 1969-12-31 23:59:59 UTC minus-one instant.
Wove and the native reference use independently initialized complete native
records. Raw time_t, errno and all nine defined standard normalized fields are
compared after the exclusive call borrow ends. Padding and extension pointers
are not snapshots. The fixture changes neither TZ nor any environment variable.

Native availability is independently observed for each standard/profile. Linux
C23 exposes timegm in strict profiles where C11/C17 hide it; those working C23
cases remain enabled. Darwin strict POSIX/XOPEN hide it in all three modes.
The separately audited timelocal name is not replaced with an invented alias.

Native contracts: [Darwin calendar conversion](https://keith.github.io/xcode-man-pages/ctime.3.html)
and [Linux timegm](https://man7.org/linux/man-pages/man3/timegm.3.html).

Linux hidden profiles retain the selected missing native function's exact name
and Driver68 packet, including argv location and LF framing. Every selected standard
and both bridge origins are replayed through the existing native-error reader.
