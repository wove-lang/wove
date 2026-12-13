<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Multibyte conversion

Bundled and project declarations call native mbstowcs and wcstombs directly. Reuse canonical WChar/Size from stddef and Char from stdio. Count wide output in elements and narrow output in bytes; retain raw Size results, native error sentinels and errno, with no output snapshot or implicit NUL promise.

The whole-string recipes execute only in explicit Darwin C17 POSIX contexts. Each origin has one ASan/UBSan aggregate with normal/early runs, three fatal capacity/termination controls and seven exact type/null rejections. Null destinations at zero/nonzero capacities and concrete allocated output with count zero are distinct tests. Exact/larger views and truncated/non-NUL output retain both-sided guards.

The mandatory C-locale phase covers ASCII, empty and high-byte native parity plus the native invalid-wide error. Darwin C accepts byte 0xff; this is deliberately not labelled an invalid byte sequence. A separately selected UTF-8 phase proves the invalid-byte Size sentinel/errno path on this tested host. A native owned scope copies and restores LC_CTYPE/errno, with exact destruction counts on ordinary/early exits. Fatal/rejection cases never alter locale. No restartable state/reset API or ps=NULL path is used.

NULL sizing follows the documented POSIX/platform contract rather than a universal ISO C assumption. No native Linux or other-target runtime qualification is inferred from the runner's generic banner.

Character conversion calls actual `mblen` and `mbtowc` through bundled and equivalent project declarations. Inputs are canonical `ConstCharCursor` values over original native Char storage, counts retain the complete native `Size` maximum, and the optional scalar output is canonical `WChar`. Callers keep input readable until the next complete character or that maximum; no full-count source-view minimum, scan or replacement storage is added. Explicit null inputs reset libc's hidden state with caller-supplied counts, including `SIZE_MAX`; nullable `mbtowc` output omits the write. Present empty input/count zero remains distinct from null reset. Its signed result and errno are compared independently against each native API, without a shared fixed result assumption across libc implementations. A native observation proves the present empty pointer is non-null and explicit absence is null, without dereferencing the zero-extent input. The actual and oracle output slots start initialized. Actual one-element ASCII/NUL backing with count two and SIZE_MAX is compared with original native calls. The former artificial short-source refusal now runs successfully with its larger native maximum. Logical empty views over real storage preserve present count-zero input, and static controls retain writable output, exact cursor identity and named source write/retirement restrictions.

These character recipes execute under ISO, POSIX, X/Open and extension profiles in C11/C17/C23 with strict O3, ASan and UBSan. Portable C-locale cases cover ASCII and NUL. Named UTF-8 locales exercise a complete character, a truncated prefix and an invalid byte through direct native result/errno oracles; the C17 extension context requires an installed named UTF-8 locale so those checks cannot silently become vacuous. Output is compared only after a successful non-reset conversion. Failure/reset paths never read the output. Each independent conversion resets its native anonymous state, and the fixture restores C locale at completion. Callers must coordinate these native stateful calls and LC_CTYPE changes; no Wove-owned conversion state is introduced.

The native [mblen](https://man7.org/linux/man-pages/man3/mblen.3.html) and [mbtowc](https://man7.org/linux/man-pages/man3/mbtowc.3.html) contracts define result, reset and initialization behavior.


`wctomb` calls the real two-operand API through both bridge origins. Its mutable
native `Char` view is checked against the current runtime `MB_CUR_MAX`; no count
is added to the C call. Null output reaches the native reset/query path with the
original canonical `WChar` operand. Independent direct native calls compare signed
results, errno and defined output bytes. Failed conversions never inspect their
undefined output prefix; caller guards remain checked.

The C and named UTF-8 phases cover ASCII, NUL (including its stored terminating
byte), an unrepresentable surrogate, and multibyte output into exact and larger
caller views. Owned locale scopes restore both locale and errno on ordinary and
early returns. Each independent conversion resets libc's anonymous state. The
C17 extension context requires UTF-8 and also proves that a view one byte below
the actual UTF-8 `MB_CUR_MAX` traps before any caller byte changes. The C-locale
short/zero-view boundary is checked in every context. Native conversion-state
coordination remains the caller's responsibility.

The [ISO C draft, section 7.24.7.3](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf)
specifies the real `wctomb` operands, native result, output limit and null query.
