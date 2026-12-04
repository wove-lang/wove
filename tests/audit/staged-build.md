<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Staged-build preparation contracts and costs

Part of [#1911](https://github.com/wove-lang/wove/issues/1911). Examined the
complete staged-build consumer and manifest on
`1e6f3e4619352babdeab7d9339dc7f7c9519e610`.

The exact argv checks describe the prepared executor's authored input contract:
compile/link flags, argument boundaries, target/SDK/profile settings, ordered
objects and library inputs. Their input source/object filenames belong to the
fixture, rather than a generated partition oracle. Retain all of these checks,
serial/parallel/full-u32 execution widths, real native executable/library proofs,
compile/link/missing-output failures and inode/byte preservation of publication.

Two cases reject a private image that aliases a link log or an existing public
entry. Preparation sets the failure before a child can launch. The executor
returns its empty receipts before passing the worker budget to the queue. Their
repetition at budgets 1, 2 and 4294967295 exercises the same preparation outcome.
Keep one budget for each of these two cases, with exact empty tool-call maps,
`-1 -1 0 0` receipts and unchanged publication preservation. Every case that
launches native or controlled work retains all three widths. No new cases are
added to replace the four duplicate invocations.

The existing consumer accepts a case-local budget list; all other case data,
platform conditions, fixtures, actions, command groups and assertions stay
unchanged. Both complete original and final host groups pass. The source audit
traces both rejections through `vacant_image` in preparation and the executor's
prelaunch return before `run_object_jobs_at`. No compiler or framework changes.

Reuse the existing staged-build fixture built by genuine final producer
`6ea7d5f2a936ff1584b09a49255cd49d2bec3b48`, retaining its original candidate
attribution. No compiler or fixture is rebuilt. Both runs use Apple Clang
21.0.0, identical native flags, all original launched-work budgets, the same
observer and fresh temporary directories. CPU includes the runner and waited
children. The original host counter omitted library consumers; the retained
actual argv log supplies the corrected six-execution count without a rerun.

| Work | Before | After |
| --- | ---: | ---: |
| Staged fixture invocations / directory setups | 30 | 26 |
| Real Clang invocations | 21 | 21 |
| Object compiles / links | 12 / 9 | 12 / 9 |
| Native executable/library consumer runs | 6 | 6 |
| Wall seconds | 10.31 | 10.85 |
| User + system CPU seconds | 5.10 | 5.25 |

These are one observed pair; the final run is slower and no speedup is claimed.
The cleanup removes four redundant preparation-only invocations/setups while
retaining every launched-work, concurrency, diagnostic and preservation proof.
The Linux ELF and Darwin Mach-O library branches remain selected by their
original host guards; this measurement uses Darwin.
