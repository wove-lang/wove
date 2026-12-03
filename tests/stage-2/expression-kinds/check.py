# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise the declaration invariant independently of any compiler build."""

import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Invoke the real allocation check against the actual registry or one deliberate declaration fault.
def check(tool, registry, manifest):
    source = registry.read_text()
    settings = json.loads("\n".join(line for line in manifest.read_text().splitlines() if not line.startswith("//")))
    with TemporaryDirectory(prefix="wove-kind-invariant-") as temporary:
        root = Path(temporary)
        for case in settings["cases"]:
            label = case["name"]
            data = source
            for before, after in case.get("replace", {}).items():
                assert data.count(before) == 1, (label, before)
                data = data.replace(before, after)
            path = root / (label + ".wove")
            path.write_text(data)
            environment = dict(os.environ, CLANG=str(root / "no-native-tool"))
            result = subprocess.run([sys.executable, str(tool), str(path)], env=environment,
                                    capture_output=True, text=True, timeout=30)
            assert result.returncode == case["exit"], (label, result)
            for stream in ("stdout", "stderr"):
                actual = getattr(result, stream)
                if stream in case:
                    assert actual == case[stream], (label, stream, result)
                if stream + "_contains" in case:
                    assert case[stream + "_contains"] in actual, (label, stream, result)
                if stream + "_prefix" in case:
                    assert actual.startswith(case[stream + "_prefix"]), (label, stream, result)
            assert path.read_text() == data, label
            print(f"{label}: passed")


if __name__ == "__main__":
    check(*(Path(value).resolve() for value in sys.argv[1:]))
