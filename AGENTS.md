<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Repository workflow

- Use `master` as the default branch and the base for pull requests.
- Use Conventional Commits for every commit subject and pull request title. Use `type: description` or `type(scope): description`, for example `docs: define repository workflow`.
- After the initial commit, make all changes on a separate branch and submit them through a pull request. Never push directly to `master`.
- Work only in your assigned folders. Use the assigned checkout as your working repository; do not substitute a temporary checkout or an unassigned worktree. Keep build output, scratch files, logs, and current delivery records in that checkout's `build/` directory.
- Before committing changes for a new or existing pull request, run `build/wovec format --git-changed` with the project profile. Include its formatting changes in the commit and run the relevant checks after formatting.
- When changing workflow action dependencies, regenerate `.github/workflows/actions.lock` with `gh actions-lock` and validate it with `gh actions-lock --verify`. Keep the lockfile machine-generated.

## Implementation notes

Represent closed semantic domains with their enum throughout fields, parameters,
results and consumers. The enum is the sole source of truth: no parallel integer,
boolean or sentinel discriminator, enum-to-value table or compatibility adapter,
including internal IR. Use alternatives and payloads for states with distinct data;
identifiers, indices, counts and native values remain numeric payload data. Native
enum representation is generated from its declaration, never a second semantic
code list. Fix minimal language or seed composition gaps rather than emulating an enum.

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

Keep fixed generated C scaffolding in embedded template files with explicit
insertion points for Wove-prepared data. Do not store boilerplate C functions,
declarations or control-flow blocks in Wove string literals or reconstruct that
fixed scaffold byte by byte. Ordinary IR-driven punctuation, operators, names,
literals and statements remain emitter logic.

Write declared names immediately after their tag, including declarations inside
C bridges and the names in generic and binding patterns. Both names of an indexed
iteration pattern precede its metadata. Named forms may interleave metadata with
ordinary operands after their names. Keep purpose notes first among metadata
entries; let the formatter place metadata around signature and condition operands.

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

Bundled standard and platform header providers expose actual native API names
and the complete caller-supplied argument contract. Do not invent `c-name`
companions, bake selectors or null arguments into signatures, or narrow native
flags to bypass a missing generic capability. Record unsupported raw contracts
in `stage-2/llvm-libc/GAPS.md` until the required language support lands. Do not
move removed wrappers into another bridge, module, library or disabled group.

Separate top-level groups inside Wove modules with blank lines. Add a blank
line before each `use` block, named type declaration (`struct`, `type`, or
`enum`), and function definition, and between constant/data groups and adjacent
sections. Surround transparent `group` forms with blank lines as for functions;
keep their closing delimiters attached to the containing form.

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

Inspect results cover the selected source graph. When changing a helper interface,
search repository-wide for its names and imports, and update and validate callers
in standalone test, benchmark and tool roots outside `stage-2/wovec.wove`.

In Wove modules under `stage-2/`, document each function, named type
declaration (`struct`, `type`, or `enum`), and control-flow block. Every `while`,
`if`, `for`, and `match` form requires its own `@doc`, including single-line
and single-child forms. Documentation requirements do not depend on formatter
line breaks.
Put a `(@doc "...")` entry first in the form's metadata. Explain the form's
purpose or an important invariant. Attach a standalone note to the existing
form it describes.

In implementation files written in other languages, place a descriptive
comment above each function definition and immediately before each multiline
control-flow block. Use the file's comment syntax.

Purpose notes are optional under `tests/`.

## Test expectations

Each test must protect a distinct observable contract. Its failure should identify
which behavior broke. Remove redundant cases and assertions without a useful
contract; do not preserve test counts or replace every removed case.

Keep behavior, ownership and ABI guarantees, useful diagnostic reasons and source
spans, complete publication, input preservation, cleanup and intended failure
boundaries. General tests must tolerate valid changes to generated byte sizes,
encoded names, temporary filenames, module grouping and internal launch counts.
Do not refresh snapshots merely to accommodate those implementation changes.
Exact-output snapshots and equality are appropriate when exact formatting,
serialization, public output or reproducibility is the stated contract; name
that purpose explicitly.

| Good | Bad |
| --- | --- |
| Check the program's result and that each owned resource is released once. | Require generated C to have a fixed byte length or encoded symbol spelling. |
| Compile a native consumer against the public ABI and check its result. | Require an ordinary build to produce exactly two modules or three Clang calls. |
| Check a diagnostic's reason and authored span; keep a distinct build-path control. | Run identical `check` argv and expectations under three old command labels. |
| Derive exact-fit, short-buffer and overflow inputs from a small fixture-owned capacity. | Scatter large fixed-size inputs through unrelated tests to reach an internal limit. |
| Inject a fault at the fixture's recorded owned path, prove it fired, then check the intended error and preserved bytes. | Guess a generated filename or accept any nonzero exit as proof of the intended failure. |
| Compare complete published artifacts using their existing inventory and verify prior inputs survive failure. | Freeze a generation manifest or assert a private file layout in an unrelated behavior test. |

Prefer an existing stock Make test target when available: it supplies the runtime,
toolchain and fixture values, including tracked runtimes and `emission_facts`.
A direct filtered invocation must preserve that exact resolved contract. Reproduce
a reported harness failure through the stock target before classifying it as a
compiler or ledger defect.

When adding a diagnostic cause, inventory existing generic and exclusion
expectations that can reach the same rejecting guard. Run their owning existing
targets with the candidate compiler and verify that each negative fixture reaches
its intended failure boundary. Reuse existing staging and runners; do not add a
second parser or framework or require a full-suite run for every cause.

Discover consumers through evaluated Make dependencies and follow each invoked
reader and its generated phases; a `check.py` or `host_recipe.py` search alone
does not cover header-profile diagnostics. For reachable header consumers, follow
`NATIVE_HEADER_CASES` through `headers/targets.tsv` and `check_native_header.py`
to `profile-cases.tsv`, `field-cases.tsv` and `optional.tsv`. Retain the reader's
standard/feature shards, both bridge origins and platform alternatives, including
focused JSON-pointer assertions and native-error branches. Matching a label,
message or numeric code alone is not a complete consumer inventory.

Dedicated diagnostic fixtures keep exact JSON and human output when wording,
serialization or explanatory evidence is their stated contract. Feature rejection
fixtures may opt into focused assertions for their intended boundary: retain the
exit status, empty stdout, diagnostic count and framing, error namespace, code,
and exact primary source location. Use unique staged byte anchors and JSON
pointers for primary coordinates; a regex may match an unrelated note instead.
Retain exact diagnostic coverage in its dedicated suite before moving a feature
case to focused assertions. Keep meaningful reason/type/ownership checks and all
artifact, preservation and execution contracts.

Graph feature rejection rows may explicitly unset `WOVE_TEST_DIAGNOSTIC_CONTEXT`
with environment `null` and assert one exact primary error record, including its
status, source coordinates and LF framing. Do not use prefix matching for errors.
Keep explanation, cause and note snapshots exact in dedicated diagnostic fixtures.

Keep dedicated capacity/boundary tests and tightly guarded fault injection where
that boundary is the contract. Mutation paths must belong to the fixture; record
the intended failure cause and verify the mutation actually occurred.

Reuse existing runners, the shared final compiler and available semantic/native
facts. Do not add a parallel compiler checker, foreign-source parser or new test
framework. Share immutable setup and avoid repeated compiler/native launches while
keeping mutable fixture state isolated.

For group cleanups, record before/after wall time, CPU time, compiler/native
launches and setup work under comparable flags, toolchain, jobs and cache state.
Explain retained contracts, removals and measured benefit. Track each examined
group; deliver focused changes without waiting for a repository-wide sweep.

## Language documentation

`QUICK-REFERENCE.md` is a short end-user syntax reference: an anchor index,
compact tables and small examples. Keep extended rules, limitations and
explanations in `docs/language-notes.md`; do not append design rationale,
implementation history or feature-delivery narratives to the quick reference.

## Copyright headers

- Start Wove source and fixtures with a named module whose first two metadata entries are
  `(@copyright "Copyright (c) 2026 wove contributors")` and
  `(@license "SPDX-License-Identifier: MIT OR Apache-2.0")`, in that order.
- Start other checked-in files with the same notices in their own comment syntax.
- Keep a shebang on the first line when present. Preserve the archived license texts verbatim.
