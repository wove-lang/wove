<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Bounded host and NIS domain queries

Both actual names run independently through bundled and project bridges, with
all caller-supplied buffer/count operands. Linux getdomainname takes canonical
Size; Darwin takes the original int. No hostname or domain is printed or changed.

The native MAXHOSTNAMELEN bound supplies the full capacity; a second call uses
one byte, which remains valid even when a native name is empty. Each call compares
raw status and errno against the same native API. Successful output is compared
through the first bounded NUL, or for the whole capacity when truncated without
one. The documented glibc gethostname error prefix is also compared. Other failed
output and padding are not interpreted. Initialized bytes beyond the supplied
capacity remain guarded. No unbounded string operation or termination assumption
is used for short buffers.

Native output contracts: [Linux gethostname](https://man7.org/linux/man-pages/man2/gethostname.2.html),
[Linux getdomainname](https://man7.org/linux/man-pages/man2/getdomainname.2.html),
[Darwin gethostname](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/gethostname.3.html),
and [Darwin getdomainname](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man3/getdomainname.3.html).

Linux hidden profiles retain the selected missing native function's exact name
and Driver68 packet, including argv location and LF framing. Every standard
and both bridge origins are replayed through the existing native-error reader.
