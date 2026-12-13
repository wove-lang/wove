# Native cursor lexical lenders

The helper regressions construct old byte and typed cursors from a shared
formal, copy/return them, and write an unrelated mutable native-element formal.
The root helper places that mutable formal first and adds another scalar formal
before the source, protecting against interpreting the constructor's file-valued
IR target as a parameter identity. Reordered and imported helper controls preserve
the same actual source. No fixed graph/module count is an expectation.

Strict C17/O3/ASan/UBSan native observers compare original source pointer and
pointee values. A native writer changes exactly the caller's destination prefix;
complete original destination values and guards are checked. While returned and
relayed cursor copies live, the independent destination is writable. After their
lexical block ends, the actual source is writable and movable again.

Five distinct controls retain actual-source write/retirement refusals after a
helper return and overlapping shared/exclusive call-argument refusal. Existing
byte-cursor, mutable acquisition, output/history, prepared-field, original-window
and generic borrowed-value owners remain authoritative for their broader rules.

The implementation follows only the already checked constructor source operand.
It does not reinterpret or change the file-valued target, reread a source binding's
later state, infer native source syntax, grant pointer access or bypass canonical
captured histories/current permissions. This is #3153's bounded prerequisite;
original native string-copy activation is delivered separately.
