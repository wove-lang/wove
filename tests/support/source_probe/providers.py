# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

from pathlib import Path


# Append each named bundled Wove provider using the same virtual paths as the source graph.
def provider_files(first, manifest):
	names = Path(manifest).read_text(encoding="utf-8").splitlines()
	headers = (name for name in names if name and not name.startswith("#"))
	return [
		[index, f"/stage-2/c-stdlib/{name}.wove", f"stage-2/llvm-libc/{name}.wove"]
		for index, name in enumerate(headers, first)
	]
