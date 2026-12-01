<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Return-value presence

Issue [#1443](https://github.com/wove-lang/wove/issues/1443) explains the two
existing `plan_statement` return-presence checks. A non-void `(return)` expects
one value and supplies zero. A void `(return expression)` expects zero and
supplies one. Central reason 31, `return_value_count`, identifies those closed
pairs as public `return.value_count`. Source code 24 and the existing primary
whole-return or supplied-expression byte span are unchanged.

The counts reuse `DiagnosticContext.arguments` and the existing
`BodyPlan.context` transport. No compiler or owned-packet record grows.
JSON exposes `expected_values` and `supplied_values`; the shared description
prepares both messages and supported-form help for JSON and human rendering.
The renderers do not check return types, parse source, or propose a deletion
that could discard effects from the supplied expression.

The independent baseline was built from actual master
`3127aa6147ee1ed266f0eac2b904a6bab53dcd06`, before the implementation.
Twenty fixed programs were captured in JSON and human modes. Cases include
both failures, interleaved metadata, imported providers, two-error recovery,
UTF-8 paths/source and physical CRLF, and an effectful call operand. Wrong
value types, extra operands on value and void returns, non-void fallthrough,
a standalone value-returning call, and earlier lexical/signature failures
retain their frozen output. Valid value and void functions are also called
by native programs returning 42.

The public manifest has 50 cases: 40 paired check observations, eight
separately frozen cc/bin failures protecting old targets and retained C, and
two native executions. In the existing argument-type manifest, only the two
JSON/human expectations for `existing-return-void-value` adopt the new
explanation. Surrounding generic code-24 contracts retain their output.

The standalone `return_values.wove` fixture runs through the public final
compiler. Fourteen packet scenarios overwrite and release both path/source
buffers and mutate the caller's context before rendering. They cover both
checked pairs, plain numeric-code fallback, absent/invalid/negative count
facts, an unknown reason, a non-source location, unavailable source, escaped
UTF-8 paths, and allocation growth. JSON exact, one-byte-short and zero
capacities and inadequate nesting leave the owned packet usable by both
renderers; sentinel bytes protect the caller's output boundaries. The long
escaped path also checks human rendering after output-allocation growth.
