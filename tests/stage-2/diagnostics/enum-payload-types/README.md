<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Enum payload diagnostics

Reason 57 explains the direct payload root of a completed enum constructor.
The selected variant's declared type comes from the copied operand seed and
retained unequal closed scalar mismatch, with the original Source24 span.
Selected enum layout, ordinal bounds and direct-first link establish the role;
no variant/declaration label or argument number is reconstructed.

The 61 paired programs cover canonical, Type.new and short variant forms,
all 18 closed scalar names as both expected and actual, selected later variants,
locals, formals, generic/imported origins, metadata and UTF8/CRLF. A mixed
owning layout confirms that the selected closed payload controls the expected
type. Earlier nominal/result, variant lookup and arity errors retain their
order, as do move/loan, literal and nested errors. Unproved whole results and
native, nominal or owning mismatches keep their existing diagnostics.

Four accepted programs run with strict warnings and sanitizers. The source
probe preserves native import-phase errors rather than guessing type facts;
the public CLI independently observes those native mismatch controls. The
19-context packet checks varied expected types, malformed/stale facts, owned
messages and bounded writers. The audited existing generic consumers remain
unchanged.
