<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

Native value helper loans retain the original nominal declaration and caller
storage. The project scalar oracle writes a value wider than 32 bits through
two mutable Wove helper calls, then reads it through two shared helpers. The
second Wove alias deliberately uses the same C spelling; both shared and
mutable mismatches must still fail before native compilation.

The bundled and project signal cases use the actual signal-set operations
through mutable and shared helpers. Darwin selects its native integer alias;
Linux selects its complete native record. Strict C17 warnings, O3, ASan and
UBSan remain enabled. Each successful case returns 42.

The remaining cases distinguish shared-to-mutable escalation, immutable caller
storage, ordered overlapping call loans (including the earlier-loan span),
shared and mutable returned loans, callable signatures and stored-reference
fields. Mutable stored-reference controls cover a native integer, a substituted
native integer and a complete native record; their call-scoped helper capability
does not grant retention in a Carrier. Rejected programs retain their exact authored diagnostic locations. Managed owner and
existing native record suites remain separate regression controls.
