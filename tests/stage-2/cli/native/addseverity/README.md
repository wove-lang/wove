<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native addseverity qualification

Clang declaration availability selects actual native contexts; unavailable APIs
are skipped without substituting a function or changing feature flags. Both
bundled and equivalent user bridges call the full two-argument GNU API directly.

The executable registers static literal text in a helper, observes it through a
later real fmtmsg call, replaces it, registers an empty string, and removes it
using native NULL. Repeated removal, negative severity and attempts to overwrite
or remove each default class preserve native error results. A default severity
still prints after those rejected operations.

ISO C stdio captures only this fixture's stderr. The oracle searches complete
native output bytes for the selected text and verifies replacement/removal;
it does not freeze platform formatting or inspect native implementation source.
No console classification executes. Generic static-cstr tests separately retain
original-address, non-static refusal and null-only library contracts.
