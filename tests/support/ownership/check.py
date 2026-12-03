# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check exact cleanup ledgers using published Wove module artifacts and the shared allocator probe."""

import json
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import mkdtemp

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "native"))
from artifacts import module_inventory


# Retain commands and raw streams so a failed ownership ledger can be inspected directly.
def execute(command, directory, name):
    result = subprocess.run(command, cwd=directory, capture_output=True, timeout=60)
    (directory / (name + ".argv.json")).write_text(json.dumps(command, indent=2) + "\n")
    (directory / (name + ".stdout")).write_bytes(result.stdout)
    (directory / (name + ".stderr")).write_bytes(result.stderr)
    return result


# Keep runtime interception separate from the probe's calls to the real host allocator.
def main():
    compiler, manifest, build = (Path(value).resolve() for value in sys.argv[1:])
    root = Path(__file__).resolve().parents[3]
    clang = [os.environ.get("WOVE_TEST_CLANG", "clang")]
    flags = shlex.split(os.environ.get("WOVE_TEST_CFLAGS", "-O1 -Wall -Wextra -Wpedantic -Werror"))
    build.mkdir(parents=True, exist_ok=True)
    build = Path(mkdtemp(prefix="run-", dir=build))
    snapshot = build / "inputs"
    # Freeze all fixture and runtime inputs before any command reads them, retaining failed attempts.
    shutil.copytree(root / "runtime", snapshot / "runtime")
    shutil.copytree(manifest.parent, snapshot / manifest.parent.relative_to(root))
    support = snapshot / "tests/support"
    support.mkdir(parents=True, exist_ok=True)
    # Shared allocator headers retain their original relative include paths in copied probes.
    for header in (root / "tests/support").glob("*.h"):
        shutil.copy2(header, support / header.name)
    manifest = snapshot / manifest.relative_to(root)
    root = snapshot
    runtime = build / "runtime.tracked.o"
    result = execute([*clang, "-std=c11", *flags, "-Dmalloc=tracked_malloc", "-Dcalloc=tracked_calloc",
                      "-Dfree=tracked_free", "-c", str(root / "runtime/wove_runtime.c"), "-o", str(runtime)],
                     build, "runtime")
    assert result.returncode == 0, result.stderr
    # Each row keeps the Wove behavior and its independent C allocation ledger external.
    for line in manifest.read_text().splitlines():
        # Comments carry the fixture notices and column names.
        if not line or line.startswith("#"):
            continue
        label, source, probe, expected = line.split("\t")
        directory = build / label
        directory.mkdir(exist_ok=True)
        probe_object = directory / "probe.o"
        # The real probe supplies authored native dependencies during the public build too.
        result = execute([*clang, "-std=c11", *flags, "-I", str(root / "runtime"),
                          "-I", str(manifest.parent), "-c", str(manifest.parent / probe),
                          "-o", str(probe_object)], directory, "probe")
        assert result.returncode == 0, (label, result.stderr)
        profile = {"profiles": [{"name": "default", "build": {"default": {
            "cflags": [*flags, "-I" + str(manifest.parent), "-Dmain=wove_test_main"],
            "ldflags": [str(probe_object)]}}}]}
        (directory / "wovec.jsonc").write_text(json.dumps(profile) + "\n")
        emitted = directory / ".wovec-cache/default/emitted/bin/modules/modules.json"
        result = execute([str(compiler), "build", str(manifest.parent / source), "-o", str(directory / "emitted")],
                         directory, "build")
        assert result.returncode == 0, (label, result.stderr)
        module_inventory(emitted)
        inventory = json.loads(emitted.read_text())
        objects = []
        # Compile the actual authored module inputs against the independent tracked runtime below.
        for row in inventory["files"]:
            if not row["input"] or row["support"] == 3:
                continue
            obj = directory / row["object"]
            result = execute([*clang, "-std=c11", *flags, "-I", str(root / "runtime"),
                              "-I", str(manifest.parent), "-Dmain=wove_test_main", "-c",
                              str(emitted.parent / row["name"]), "-o", str(obj)], directory, row["name"] + ".compile")
            assert result.returncode == 0, (label, result.stderr)
            objects.append(str(obj))
        program = directory / "program"
        result = execute([*clang, "-std=c11", *flags, *objects, str(probe_object),
                          str(runtime), "-o", str(program)], directory, "link")
        assert result.returncode == 0, (label, result.stderr)
        result = execute([str(program)], directory, "run")
        assert result.returncode == int(expected) and not result.stdout and not result.stderr, (label, result)


# The script accepts only explicit compiler, case manifest, and retained build paths.
if __name__ == "__main__":
    main()
