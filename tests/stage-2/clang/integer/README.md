<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Native integer carrier facts

`witness.c` uses the same private typedef identity and unevaluated integer
operation as the compiler. Capture both matching declarations with:

```sh
clang -std=c17 -Wno-everything -DCARRIER_MODE=6 \
  -Xclang -ast-dump=json \
  -Xclang -ast-dump-filter=wvpr_native_scalar_types_test00 \
  -fsyntax-only witness.c
```

Modes 0 through 9 cover an integer typedef whose name contains `enum`, a direct
integer, promoted signed char, bool, a named enum, a qualified enum through two
typedefs, an anonymous enum typedef, 65-bit and 128-bit integers, and a qualified
integer typedef chain. The last two widths remain native C types throughout.

`cases.jsonc` retains the semantic `kind`, `type`, `inner`, operator and value
fields from these captures. Locations and process-specific addresses are
omitted; a retained typedef address is replaced with `<typedef>`. Each case
contains adjacent documents and its expected error and layout row. `none`
means no row. The Wove fixture joins documents without depending on their order.

The remaining cases remove or corrupt individual facts, change the private
identity or operator, or duplicate/reorder documents. Enum rejection follows
`EnumType` in the typedef's semantic tree. An anonymous enum's rendered
`desugaredQualType` can be its typedef name, so that string is not enum evidence.
The integer operation stays inside `sizeof`; its zero pointers are never
evaluated or dereferenced at runtime.
