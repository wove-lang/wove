<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

The grouped C17 extension context runs conversions and all IPv6 predicates for
both bundled and project bridges under ASan/UBSan. All address storage is a
complete native record. IPv6 tests never cast a Wove byte buffer or assume a
record extent. Native predicates use the C header on the same live value.

Conversions compare independent native function-pointer calls, defined fields,
raw status/errno, invalid text, zero/short/exact/header-sized format capacities,
full suffix guards, and owned snapshots after erasing their original backing.
Failed parse/format output is unread. Normal and early conversion exits release
the owned Wove buffers and snapshots. No sockets, network requests or external
files are created. The classful legacy calls preserve their native behavior.

A single fatal-control executable per conversion origin checks both format
bounds and embedded-NUL input. Check-only controls retain exact native family
identity despite void-pointer lowering, native Char elements, writable parse
output and explicit null exclusion. Existing infrastructure stages every case;
there are no header/prototype audits or per-function native setup processes.

The native record-value extension adds the legacy IPv4 by-value consumers to
the existing conversion aggregate. It compares classful scalar results and
reconstructed native records, then proves inet_ntoa snapshots survive an
independent later native call overwriting its static text. Both local native
values and freshly returned record expressions use the same direct C ABI.
