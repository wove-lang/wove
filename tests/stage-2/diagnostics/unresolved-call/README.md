<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Ordinary call-target diagnostics

These applications were frozen against merged master `4f927108` before the
explanation changed. Their original codes, token coordinates, human excerpts
and successful controls determine the expectations. Only the completed
ordinary bare-name concrete-target failure adds `name.unresolved_call` and
the owned `call` reference subject. A present unapplied generic reaches the
same failure without proving that its declaration is absent.

The public native manifest checks all 32 cases in JSON and human modes,
including lookup order, non-callable shadows, substitutions, ABI entry,
specializations and other excluded name contracts. Imported and aliased
generic failures also run through check, cc and bin, preserving the
provider's authored UTF-8/CRLF byte span. Three successful direct, lexical
and substituted-operation programs build and return 42.

`cases.tsv` freezes the same graph errors and explicitly checks reason-only
context with absent declaration and cause evidence. The standalone
`../call_reference.wove` packet fixture checks both presentations after
overwriting source and filename buffers, unavailable source, a plain code-34
record, exact/short writer capacities and an 8192-byte reference name.
