<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Assignment target ownership evidence

[#1642](https://github.com/wove-lang/wove/issues/1642) preserves the existing
ownership context returned by `check_statement_target`. The failed target
still precedes the assignment value; no target, type or loan check repeats.
The existing packet owns both JSON and human explanations.

The 29 programs provide 58 paired check-only views, twelve production cc/bin
failures protecting previous targets and C, and six native controls returning
42: 76 public cases. Sixteen programs adopt independently located original
binding/cause spans, with unchanged primary Source 39 or Source 24 spans.
Twenty-three graph cases preserve the prior error row and adopt only the
known context/binding/evidence rows. The separate 28-case guard unit covers
all existing ownership reason/code combinations, absent causes, wrong numeric
namespaces and unknown reasons. These synthetic guard cases do not claim that
every ownership family is reachable through each field-target spelling.

Adopted programs cover canonical `struct:get`, `.get` receivers and slash paths,
whole and nested projected moves, unfilled owning storage, admitted named
shared/exclusive array-field loans, mutable formals, generics, imported bodies,
UTF-8 paths/source and physical CRLF. Correct replacements, an independent
sibling after a field move, and a loan whose `if` arm ended remain admitted.

Named shared whole-record borrows are now admitted by #1351. Their former
unsupported-initializer control and `struct-field-store-types/earlier-loan`
therefore reach the field assignment and retain the actual named loan, its
binding and original borrow span. Scalar-field borrow initializers remain a
separate unsupported capability control. The `earlier-move` companion retains
its independently adopted move evidence. Non-record receivers, immutable targets,
unknown names/fields, malformed targets and wrong assignment values retain
existing diagnostics and precedence. Source 102 and reasons 40/41 remain
reserved for naming preparation.
