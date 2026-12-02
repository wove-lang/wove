<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Same-type conversion warnings

`cli/native/conversion-warnings.tsv` checks the existing supported receiver,
qualified, destination-qualified and generic integer conversion forms, plus
floating `from` conversions. Expected JSON and human evidence comes from exact
authored byte anchors and concrete checked types. Physical CRLF, quoted UTF-8
paths, two distinct chain-prefix spans, nested spans, profile-derived roots,
output preservation and successful check-only status are explicit controls.

Generic calls retain separate concrete u32/u64 evidence but deduplicate repeated
calls of one specialization. No generic-definition or floating removal advice
is emitted. A shared provider reports once per successful root. An invalid root
keeps its error while a separate valid root can warn; an excluded graph retry,
invariant violation or unused selector cannot produce a warning instead of its
real failure.

`nominal-conversion` and `nominal-identity` use distinct trusted native types
with the same authored C spelling. Conversion between them remains necessary;
an identity of Second names Second rather than another layout/provider. Native
Size identity is supported. `unselected-bridge-type`, the ordinary record target
and the float receiver spelling remain unsupported, with their original errors.
The default C11 i256 capability failure remains fatal without warnings.

Ordinary cc/bin preserve compilation and result 42. A native observable counter
checks exactly one operand evaluation; an existing narrowing trap still fails at
runtime. No conversion or checked IR is removed by the warning implementation.

The companion `diagnostics/conversion_warnings.wove` unit owns its type, path and
source after producer buffers are overwritten and released. It checks both
renderers, exact/short/zero JSON capacities, sentinels, repeat rendering and the
unchanged error-code-1 namespace. The self-host check-only consumer explicitly
accepts only structured warning-1 records while retaining status and artifact
preservation checks.
