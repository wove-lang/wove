<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

Bundled and equivalent project bridges exercise the actual native regex APIs
under all three C standards and four stock feature profiles. The native oracle
forwards every operand and result to libc; its shared link unit observes original
pattern addresses/bytes/flags and exact cleanup after Wove main returns.

The base control protects signed native offset/record layout, failed compilation,
error-size queries, bounded and truncated diagnostics, nullable operands, retry,
public subexpression counts and explicit plus automatic successful cleanup.
Native availability selects additional original binary REG_PEND input and
unattempted prepared REG_ATOI diagnostics. No native implementation is replaced,
no flags are narrowed, and no diagnostic text or native object size is frozen.
The same native lifecycle control now executes matching and nonmatching inputs,
checks public submatch offsets including unmatched sentinels, and passes an
original maximum native count and null output under successful REG_NOSUB.

When Clang reports REG_STARTEND, the execution control uses nonterminated and
embedded-NUL original windows, zero output count, moved NOSUB ownership with a
maximum count, empty one-past intervals, and surrounding record/input guards.
Exact refusal runs protect the required first record independently of NOSUB and
count, plus signed, ordered and original-window interval bounds. The native oracle
aborts before invalid libc access if a Wove refusal regresses; every accepted
call forwards the original pointer, count, record pointer and flags unchanged.

The same lifecycle executable also rejects a positive-capacity null diagnostic
output at its exact authored operand before native entry. A test-only forwarding
guard aborts before any invalid libc call if that refusal regresses. Native null
outputs at zero capacity and independently nullable object operands remain valid.

The STARTEND fixture keeps its original three-byte descriptor nonterminated.
Its backing has a nonzero matching guard just beyond that window, followed by
a physical NUL for Linux sanitizer interception. Empty one-past matching still
must ignore that guard. The original maximum-count NOSUB call uses a nonempty
no-match interval; a separate zero-count call verifies successful combined
STARTEND/NOSUB execution. Ordinary successful NOSUB with maximum count and null
output remains covered by the lifecycle control. All original native counts,
pointers and flags are forwarded, and ASan/UBSan stay enabled. This arrangement
avoids the interceptor's unconditional string scan and success-only output-range
annotation without changing the provider's raw contract.

`make test-native-regex-startend-oracle` separately executes the successful
STARTEND/NOSUB maximum-count call with a nonnull first record and entirely
nonterminated backing. It calls libc directly with the original operands,
checks surrounding records and every input byte, and frees the compiled regex
once. This native control uses strict optimized compilation and UBSan without
ASan's interceptor; the Wove integration cases retain full ASan/UBSan coverage.
Clang selects native REG_STARTEND availability, and an unavailable target is
reported explicitly rather than counted as an execution. The control participates
in the stock regex group and native-header CI partitions.
