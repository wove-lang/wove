<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Repository workflow

- Use `master` as the default branch and the base for pull requests.
- Use Conventional Commits for every commit subject and pull request title. Use `type: description` or `type(scope): description`, for example `docs: define repository workflow`.
- After the initial commit, make all changes on a separate branch and submit them through a pull request. Never push directly to `master`.

## Implementation notes

Wove parses Wove. Clang parses C. Consume Clang's structured JSON and native
toolchain facts required for target selection, representation and compilation.
Do not add handwritten parsers, lexers, inspectors or interpreters for C or
other foreign programming-language source, headers or preprocessor text. This
boundary also applies to bootstrap, build tools and tests; no dormant copies,
opt-in flags or alternate routes may bypass it. Generate native input for the
toolchain instead. Record missing IR or structured native facts as capability
gaps rather than reconstructing foreign-language semantics in Wove.

Make's native compiler recipes must use the public CLI, profiles, and normal
single-executable `CLANG` environment interface used by direct invocations.
Fix configuration gaps in Wove instead of adding private Make adapters.

General tests use the final release compiler, `build/wovec`, through Make's
shared `TEST_COMPILER` default. Keep a different compiler explicit only when
the test's purpose is to verify the seed, bootstrap, intermediate compiler,
or a stage comparison. Classify by purpose, including unit and probe
generation; an existing harness dependency is not a stage-specific exception.
Keep the tested program's flags, profiles, diagnostics, and native proofs unchanged.

The installed compiler may launch Clang and the native linker for
toolchain work. Use native bridges for filesystem operations, environment
queries, cleanup, and other work inside the compiler process.

When compiler work exposes a Wove language gap, land the smallest language
slice that supports the intended source before landing the code that uses it.
Use the archived compiler as the behavioral reference for ports. Keep Stage 1
extensions scoped to what the seed needs to build shared compiler source.

Split reusable logic into focused modules. Organize related modules in
directories named for their purpose, with short module filenames inside
each group. For example, keep the Stage 2 scanner in `stage-2/source/scan.wove`.

Write declared names immediately after their tag, including declarations inside
C bridges and the names in generic and binding patterns. Both names of an indexed
iteration pattern precede its metadata. Named forms may interleave metadata with
ordinary operands after their names. In new implementation code, keep purpose
notes immediately after the opening names.

Start a C bridge with `(bridge c-header "<header.h>"`. Place its metadata
prefix after the quoted header and before its members.

Trust user and bundled bridge declarations 100%. Wove checks Wove calls,
types, arity, ownership, borrowing and lifetimes against the declared Wove
bridge. Do not compare that declaration with C headers through handwritten
inspection, JSON compatibility proofs, macro-shape audits or other bespoke
validation. Clang owns native semantics and reports mismatches while compiling
the emitted C. Structured native facts may supply information required for
lowering; they must not revalidate the
bridge specification. Every pragma and Wove check applies equally to bundled
and equivalent user bridges.

Separate top-level groups inside Wove modules with blank lines. Add a blank
line before each `use` block, named type declaration (`struct`, `type`, or
`enum`), and function definition, and between constant/data groups and adjacent
sections.

Prefer supported `wovec inspect` queries for semantic identity, resolved references
and caller/callee questions. For a known symbol, start with
`wovec inspect function --name NAME --file FILE [ROOT]` to obtain its contract,
references and call edges in one request. Use the same `--name`/`--file` selector
with `declaration`, `references`, `callers` or `callees` for individual queries.
Use `inspect symbols TEXT [ROOT]` to discover names. `--file` identifies the
canonical defining file; imported aliases remain reference spellings. Ambiguous
names return candidates with locations: use a returned line/column or name-span
start for shadowed locals. Expression queries use a precise source position,
including `--file FILE --line LINE --column COLUMN`. Use `inspect module` for
selected import relationships. Apply this guidance when relevant; it does not
require an inspect call before every edit.

In Wove modules under `stage-2/`, document each function, named type
declaration (`struct`, `type`, or `enum`), and multiline control-flow form.
Put a `(:doc "...")` entry first in the form's metadata. Explain the form's
purpose or an important invariant. Attach a standalone note to the existing
form it describes.

In implementation files written in other languages, place a descriptive
comment above each function definition and immediately before each multiline
control-flow block. Use the file's comment syntax.

Purpose notes are optional under `tests/`.

## Language documentation

`QUICK-REFERENCE.md` is a short end-user syntax reference: an anchor index,
compact tables and small examples. Keep extended rules, limitations and
explanations in `docs/language-notes.md`; do not append design rationale,
implementation history or feature-delivery narratives to the quick reference.

## Copyright headers

- Start Wove source and fixtures with a named module whose first two metadata entries are
  `(:copyright "Copyright (c) 2026 wove contributors")` and
  `(:license "SPDX-License-Identifier: MIT OR Apache-2.0")`, in that order.
- Start other checked-in files with the same notices in their own comment syntax.
- Keep a shebang on the first line when present. Preserve the archived license texts verbatim.
