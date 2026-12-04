# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Build the timing owner ledger from its published aggregation inputs."""

import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support/ownership"))
from check import execute, tracked_aggregation
from artifacts import module_inventory


# Keep native clock and entry interception on the original generated unit boundaries.
def main():
    clang, manifest, probe, program, *flags = sys.argv[1:]
    manifest, probe, program = (Path(value).resolve() for value in (manifest, probe, program))
    module_inventory(manifest)
    inventory = json.loads(manifest.read_text())
    assert inventory["version"] == 3, manifest
    directory = program.parent / "owner-instrumented"
    directory.mkdir()
    source = tracked_aggregation(directory, manifest, inventory)
    by_name = {row["name"]: row for row in inventory["files"]}
    runtime = Path(__file__).resolve().parents[3] / "runtime"
    objects = []
    commands = []
    # Every compiled input and selected object comes from the complete published manifest.
    for name in inventory["sources"]:
        row = by_name[name]
        obj = directory / row["object"]
        command = [clang, *flags, "-I", str(runtime), "-Dmain=wove_test_main",
                   "-Dclock_gettime=fixture_clock_gettime", "-Dgetrusage=fixture_getrusage",
                   '-DWOVE_TRACK_RUNTIME="tracked-runtime-original.c"', "-c", str(source / name), "-o", str(obj)]
        result = execute(command, directory, name + ".compile")
        assert result.returncode == 0, (command, result.stderr)
        commands.append(command)
        objects.append(str(obj))
    command = [clang, *flags, str(probe), *objects, "-o", str(program)]
    result = execute(command, directory, "link")
    assert result.returncode == 0, (command, result.stderr)
    commands.append(command)
    (directory / "receipt.json").write_text(json.dumps({"manifest": str(manifest),
        "sources": inventory["sources"], "objects": objects, "commands": commands}, indent=2) + "\n")


# Keep the fixture command explicit when this helper is imported for inspection.
if __name__ == "__main__":
    main()
