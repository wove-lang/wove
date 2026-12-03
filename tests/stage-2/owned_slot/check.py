# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compile independent slot consumers and verify their shared callback at runtime."""

import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
from tempfile import mkdtemp


# Retain exact native commands and raw streams before checking each result.
def execute(command, directory, name):
    result = subprocess.run(command, capture_output=True, timeout=60)
    (directory / (name + ".stdout")).write_bytes(result.stdout)
    (directory / (name + ".stderr")).write_bytes(result.stderr)
    (directory / (name + ".json")).write_text(json.dumps({
        "argv": command, "exit": result.returncode}, indent=2) + "\n")
    assert result.returncode == 0 and not result.stdout and not result.stderr, (name, result)


# Keep every translation unit separate until the explicit native link in each C mode.
def main():
    clang, build = sys.argv[1:]
    root = Path(__file__).resolve().parents[3]
    source = Path(__file__).resolve().parent
    build = Path(build).resolve()
    build.mkdir(parents=True, exist_ok=True)
    build = Path(mkdtemp(prefix="owned-slot-", dir=build))
    flags = [*shlex.split(os.environ.get("WOVE_TEST_CFLAGS", "")), "-O3", "-Wall", "-Wextra",
             "-Wpedantic", "-Werror", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
    # Each mode checks both the shared-header boundary and the unchanged combined macros.
    for mode in ("c11", "c17", "c23"):
        directory = build / mode
        directory.mkdir()
        objects = []
        inputs = [root / "runtime/wove_runtime.c",
                  *(source / name for name in ("definition.c", "consumer_a.c", "consumer_b.c", "main.c"))]
        # Compile independent consumers so a hidden private callback or duplicate layout cannot pass.
        for index, path in enumerate(inputs):
            obj = directory / (str(index) + ".o")
            execute([clang, "-std=" + mode, *flags, "-I", str(root / "runtime"),
                     "-c", str(path), "-o", str(obj)], directory, "compile-" + str(index))
            objects.append(str(obj))
        program = directory / "program"
        execute([clang, *flags, *objects, "-o", str(program)], directory, "link")
        execute([str(program)], directory, "run")
        print(mode + ": passed", flush=True)


# This is a runtime ABI fixture, not a seed or compiler-generation route.
if __name__ == "__main__":
    main()
