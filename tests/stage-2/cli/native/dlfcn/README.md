<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# Nullable native loader paths

`make test-native-dlfcn` uses the existing header/profile runner for bundled
and equivalent user bridges. Null paths open the main program; a supplied
missing path retains native failure and a copied `dlerror` diagnostic. Explicit
`dlclose` consumes a successful owner. Optional GNU `dlmopen` uses caller-selected
`LM_ID_BASE` for null and `LM_ID_NEWLM` for the supplied missing path. Native
headers select availability; no replacement operation is provided.

Both origins clear and inspect the loader error around missing and known
symbol lookups. The optional address query consumes the lookup immediately.
The GNU namespace query checks the caller's initialized output after success.
An unrelated constant in the same call must fail at the request operand.

The extra stock target `test-native-loader-paths` uses `host_recipe.py` to compile
a real fixture-owned shared image. Its native constructor/destructor append
load/unload events; the image is never linked into the consumer. Wove checks
those events **before process exit**, after ordinary and early helper returns,
and after an explicit consuming `dlclose`. Failed null handles must not close
an acquired image or interfere with the next operation. `RTLD_NOW` and
`RTLD_LAZY` remain caller operands. All three acquisitions must produce exactly
three load/unload pairs, with empty program streams.

Both bridge origins exercise the same original native APIs. On Linux, GNU
cleanup controls run only when Clang accepts the actual `dlmopen` declaration;
they cover real base and new namespaces. The fixture image uses ordinary native
code, without sanitizer instrumentation that would depend on the caller's
sanitizer runtime in an isolated namespace. Wove consumers retain strict C17,
O3, warnings-as-errors and ASan/UBSan. A platform without GNU loader namespaces
does not qualify their runtime behavior. The caller must pass `LM_ID_BASE` for
a null `dlmopen` path and obey native namespace/flag restrictions.
