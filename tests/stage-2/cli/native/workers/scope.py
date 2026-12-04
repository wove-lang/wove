# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compile published worker units against the existing scope-intercepted runtime."""

import json
import os
from pathlib import Path
import shlex
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "support/ownership"))
from check import execute, tracked_aggregation
from artifacts import generation_snapshot, module_inventory


# Preserve every physical input while intercepting only its actual runtime member.
def main():
    clang, manifest, observer, program, *arguments = sys.argv[1:]
    manifest, observer, program = (Path(value).resolve()
        for value in (manifest, observer, program))
    split = arguments.index("--link")
    compile_flags, link_flags = arguments[:split], arguments[split + 1:]
    module_inventory(manifest)
    before = generation_snapshot(manifest)
    inventory = json.loads(manifest.read_text())
    assert inventory["version"] == 3, manifest
    by_name = {row["name"]: row for row in inventory["files"]}
    by_source = {unit["source"]: unit for unit in inventory["units"]}
    assert observer.is_file(), observer
    directory = program.parent / "worker-instrumented"
    directory.mkdir()
    source = tracked_aggregation(directory, manifest, inventory, Path(__file__).with_name("scope-runtime.c"))
    runtime_flags = shlex.split(os.environ.get("WOVE_TEST_CFLAGS", ""))
    objects, sources, commands = [], [], []
    # Mixed units retain all generated members and the runtime's original normal flag prefix.
    for name in inventory["sources"]:
        obj = directory / by_name[name]["object"]
        prefix = runtime_flags if by_source[name]["runtime"] else []
        command = [clang, *prefix, *compile_flags, '-DWOVE_TRACK_RUNTIME="tracked-runtime-original.c"',
                   "-c", str(source / name), "-o", str(obj)]
        result = execute(command, Path.cwd(), "worker-instrumented/" + name + ".compile")
        assert (result.returncode, result.stdout, result.stderr) == (0, b"", b""), (command, result)
        sources.append(name)
        objects.append(str(obj))
        commands.append(command)
    assert sources == inventory["sources"], sources
    command = [clang, *link_flags, *objects, str(observer), "-o", str(program)]
    result = execute(command, Path.cwd(), "worker-instrumented/link")
    assert (result.returncode, result.stdout, result.stderr) == (0, b"", b""), (command, result)
    commands.append(command)
    assert generation_snapshot(manifest) == before, manifest
    (directory / "receipt.json").write_text(json.dumps({"manifest": str(manifest),
        "sources": inventory["sources"], "compiled_sources": sources, "objects": objects,
        "units": inventory["units"], "runtime_flags": runtime_flags, "observer": str(observer),
        "commands": commands}, indent=2) + "\n")


# Keep the native fixture transport executable through its explicit recipe.
if __name__ == "__main__":
    main()
