<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Active managed native scalar fields

The project-owned `fixture_box` declares public numeric/bool fields and lifecycle metadata in the same native struct. Its scalar values, original native address, initialization count and exact destructor effects protect canonical owner representation, shared/mutable/generic helper loans, imported aliases, failed retry followed by success, moves and cleanup. An immediate scalar read before a later exclusive argument is captured before a real native mutation; the reverse order is rejected as overlap. Native typedefs retain exact identity, including imported canonical `Size`.

The independent actual `regcomp` control reads `regex_t.re_nsub` as canonical `Size` through an imported owner alias, both directly and through a shared helper, and again after moving the owner. It uses the actual native constant and native destructor. Strict C17, optimization and ASan/UBSan apply to all executable controls.

Runtime failures require active state on the original wrapper: successful initialization of another object cannot authorize an untouched read; failed-only storage cannot yield a field or enter an ordinary owner helper even after a permitted native diagnostic read. The native observation marker must remain absent. Static rejections preserve moved/consumed values, whole-owner overlap, exact scalar types, unknown fields, and closed pointer/array/nested-record/member-reference/member-write contracts. Managed storage must not become an implicitly copyable record, a constructed native aggregate, an embedded Wove field or an ordinary owning array element.
