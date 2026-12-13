<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Wove Language

Syntax highlighting and delimiter pairing for canonical Wove S-expressions in
Visual Studio Code. The extension selects Wove mode for `.wove` files.

## Build and install

With Node.js 22 or later and npm available, run `make vscode` from the
repository root. In VS Code, choose **Extensions: Install from VSIX...** and
select `build/editors/vscode/wove-language.vsix`.

Run `make test-vscode` to check token scopes with the official TextMate/Oniguruma
tokenizer without packaging. Test dependencies stay under the selected `BUILD_DIR`.

## Editing Wove

The grammar highlights form tags, names, metadata, types, and literals.
Hyphenated C interop heads such as `(@pragma (c-ext-cstr path))` and
`(@pragma (c-ext-owned (drop fclose)))` use the ordinary form-head highlighting.
The compiler rejects retired contract heads with replacement guidance; an
ordinary identifier such as `c_owned` remains valid.
It recognizes qualified constructors such as `Point:new`, `Point:alloc`, and
`Status:Ok`.
Inferred prefix operations such as `(:add left right)` and `(:to-u32 value)`
share the operation highlighting of explicit type operations. Chained heads such
as `(:add.to-u32 left right)` highlight each operation independently. Builtin
type names use the same type scope in parameter and operation-receiver positions.
Fixed array forms such as `[]u64{8}`, including nested arrays and operation
suffixes, retain separate prefix, element-type, extent and operation scopes.
The active theme chooses the colors.
Optional presence predicates such as `(optional:none? value)`, `(:some? value)`
and `record/value.none?.not?` use the same question-mark operation highlighting.
Conversion operations such as `i32:to-u32` and `index.to-u32` use the
same operation highlighting as other qualified or receiver forms.
Adjacent expression suffixes such as `((a.add b).add c)` and
`(call next).inc` use that highlighting too.
Double-quoted strings use JSON escapes. Raw backtick strings can span lines and
use a doubled backtick for an embedded backtick. Parentheses, double quotes,
single quotes, and backticks pair while typing and can surround a selection.

See the [Wove quick reference](https://github.com/wove-lang/wove/blob/master/QUICK-REFERENCE.md)
for the current syntax.

Place assignment such as `(count.set count.inc)` and `(header/size.set value)`
uses the assignment highlight. Array `(data.set index value)` retains its
existing element-write syntax.
