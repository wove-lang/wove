<!-- Copyright (c) 2026 wove contributors -->
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->

# Readonly builtin references

Ordinary helpers read exact primitive pointees, preserve generic identity and
forward original shared references through bounded immutable aliases. Repeated
shared arguments may alias; return from a synchronous call or the end of a named alias's block permits later exclusive mutation.
A named primitive or observed native scalar alias preserves the original pointer
and lexical lender when a helper also consumes an unrelated owned array. The
native witness checks the original pointee address, value and unchanged array backing.
The additional primitive control protects high bits of signed/unsigned128-bit reads and half/single floating representations; bool and double have native callback controls.
Existing target-availability tests retain the unsupported floating boundaries.

Native controls exercise typed and explicitly erased callbacks under strict
C11/C17/C23 with sanitizers. The pointer-returning receiver proves the original
address survives adaptation; bool and double callbacks retain distinct native
representations. Exact raw qsort/bsearch declarations additionally sort builtin
storage and use an independent i64 key over i32 elements. These are authored user
bridges, not bundled provider activation. Results use existing opaque presence
only. The retained native-alias assessment is distinct evidence, not a workaround.

Refusals protect assignment and exclusive reborrow through a shared formal,
reference escape and result/storage boundaries, callable/void exclusions, exact
native nominal mismatch, mutable/retained/dynamic callbacks and moved backing
ownership. Focused diagnostics retain status, empty stdout, JSON framing, code,
message and exact authored primary; the move case also retains its reason and
binding/transfer evidence. A live named alias keeps its lexical loan until its block ends.
