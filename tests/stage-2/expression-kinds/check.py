# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise the declaration invariant independently of any compiler build."""

import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Invoke the real allocation check against the actual registry or one deliberate declaration fault.
def check(tool, registry):
    source = registry.read_text()
    cases = [
        ("current", None, None, None),
        ("ordinary-pending-609", "(let pending_optional_read 647u32)", "(let pending_optional_read 609u32)", "duplicate expression kind 609: array_try_alloc_kind and pending_optional_read"),
        ("float-overlap", "204u32", "118u32", "overlaps reserved f32_operator [118, 129)"),
        ("comparison-overlap", "204u32", "1024u32", "overlaps reserved comparison [1024, 3072)"),
        ("count-reservation", "204u32", "4479u32", "overlaps reserved bit_count [4224, 4480)"),
        ("exclusive-float-end", "204u32", "545u32", None),
        ("exclusive-count-end", "204u32", "4480u32", None),
    ]
    with TemporaryDirectory(prefix="wove-kind-invariant-") as temporary:
        root = Path(temporary)
        for label, before, after, failure in cases:
            data = source
            if before is not None:
                assert data.count(before) == 1, (label, before)
                data = data.replace(before, after)
            path = root / (label + ".wove")
            path.write_text(data)
            environment = dict(os.environ, CLANG=str(root / "no-native-tool"))
            result = subprocess.run([sys.executable, str(tool), str(path)], env=environment,
                                    capture_output=True, text=True, timeout=30)
            assert result.returncode == (1 if failure else 0), (label, result)
            if failure:
                assert not result.stdout and failure in result.stderr, (label, result)
            else:
                assert not result.stderr and result.stdout.startswith("expression kinds: "), (label, result)
            assert path.read_text() == data, label
            print(f"{label}: passed")


if __name__ == "__main__":
    check(*(Path(value).resolve() for value in sys.argv[1:]))
