<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native fmtmsg qualification

Both provider origins call the actual six-argument `fmtmsg` API. Constants are
compared with the selected native header, including the native `long` null
classification. Runtime cases retain caller-selected classification and severity,
each independently nullable text operand, no-output classification, and native
handling of invalid labels and unknown severity values.

ISO C stdio redirects this isolated program's stderr to fixture-owned files.
The oracle forwards every operand unchanged to a native reference call and
compares the actual status and complete output bytes. It also checks that a
fully populated printing case emits output and the no-output case emits none.
This tests public formatting and omission behavior without platform-specific
message goldens. No console classification executes and no syslog API is called.

The stock header harness owns native standards, feature flags, strict warnings,
both origins and four context shards. GNU severity registration/removal is a
separate retained-null capability gap, tracked in #2931.
