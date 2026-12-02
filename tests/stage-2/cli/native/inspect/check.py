# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run manifest-owned saved-file scenarios and JSON assertions without language analysis."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import time


# Select ordinary JSON pointers and wildcard children for manifest-owned assertions.
def select(value, pointer):
    values = [value]
    for token in pointer.split("/")[1:]:
        token = token.replace("~1", "/").replace("~0", "~")
        if token == "*":
            values = [child for parent in values for child in (parent.values() if isinstance(parent, dict) else parent)]
        else:
            values = [parent[int(token)] if isinstance(parent, list) else parent[token] for parent in values]
    return values


# Resolve explicit byte anchors and saved results as data, without interpreting Wove syntax.
def resolve(value, root, compiler, saved):
    if isinstance(value, str):
        return value.replace("{root}", str(root)).replace("{wovec}", compiler)
    if isinstance(value, list):
        return [resolve(item, root, compiler, saved) for item in value]
    if not isinstance(value, dict):
        return value
    if "offset" in value:
        anchor = value["offset"]
        return (root / anchor["file"]).read_bytes().index(anchor["needle"].encode()) + anchor.get("add", 0)
    if "size" in value:
        return (root / value["size"]).stat().st_size + value.get("add", 0)
    if "saved" in value:
        return select(saved[value["saved"]], value.get("pointer", ""))[0]
    return {key: resolve(item, root, compiler, saved) for key, item in value.items()}


# Apply only generic comparisons; query semantics and expected values stay in the manifest.
def check_json(value, checks, root, compiler, saved):
    for check in checks:
        actual = select(value, check["pointer"])
        for operation, raw in check.items():
            if operation == "pointer":
                continue
            expected = resolve(raw, root, compiler, saved)
            if operation == "equals":
                passed = actual == [expected]
            elif operation == "not_equals":
                passed = actual != [expected]
            elif operation == "length":
                passed = len(actual[0]) == expected
            elif operation == "contains":
                passed = expected in actual[0]
            elif operation == "truthy":
                passed = bool(actual[0]) == expected
            elif operation == "any_contains":
                passed = any(expected in item for item in actual)
            elif operation == "any_equals":
                passed = expected in actual
            else:
                raise ValueError(f"unknown assertion {operation}")
            assert passed, (check, actual, expected)


# Copy external fixtures and materialize generic repetition recipes for large-input cases.
def prepare(step, fixtures, root):
    for destination, source in step.get("copy", {}).items():
        shutil.copyfile(fixtures / source, root / destination)
    for name in step.get("remove", []):
        (root / name).unlink()
    for name, target in step.get("symlink", {}).items():
        (root / name).symlink_to(target)
    for name, recipe in step.get("generate", {}).items():
        data = (fixtures / recipe["template"]).read_bytes()
        for marker, replacement in recipe.get("replace", {}).items():
            data = data.replace(marker.encode(), bytes.fromhex(replacement["hex"]) * replacement.get("repeat", 1))
        (root / name).write_bytes(data)


# Snapshot declared inputs, including absence, so each process must preserve its source state.
def snapshot(root, names):
    return {name: (root / name).read_bytes() if (root / name).exists() else None for name in names}


# Execute one manifest process and retain its parsed JSON for later cross-request assertions.
def run(step, settings, root, compiler, saved, environment):
    before = snapshot(root, settings.get("preserve", []))
    argv = [str(resolve(word, root, compiler, saved)) for word in step["argv"]]
    start = time.monotonic()
    result = subprocess.run(argv, cwd=root, env=environment, capture_output=True, timeout=30)
    assert result.returncode == step.get("exit", 0), (step["id"], result)
    parsed = None
    for stream in ["stdout", "stderr"]:
        raw = getattr(result, stream)
        if stream in step:
            assert raw.decode() == step[stream], (step["id"], stream, raw)
        if stream + "_contains" in step:
            assert step[stream + "_contains"].encode() in raw, (step["id"], stream, raw)
        if stream + "_json" in step:
            assert raw.endswith(b"\n"), (step["id"], stream, raw)
            value = json.loads(raw)
            check_json(value, step[stream + "_json"], root, compiler, saved)
            if stream == "stdout":
                parsed = value
    assert snapshot(root, before) == before, step["id"]
    assert not any((root / name).exists() for name in settings.get("absent", [])), step["id"]
    saved[step["id"]] = parsed
    print(f'{step["id"]}: passed ({(time.monotonic() - start) * 1000:.1f} ms)', flush=True)


# Load external data and run every scenario through the selected final compiler.
def main(compiler, manifest):
    settings = json.loads("\n".join(line for line in manifest.read_text().splitlines() if not line.startswith("//")))
    with TemporaryDirectory(prefix="wove-query-") as temporary:
        root = Path(temporary).resolve()
        prepare({"copy": settings["files"]}, manifest.parent, root)
        for name in settings.get("executables", []):
            (root / name).chmod((root / name).stat().st_mode | 0o111)
        environment = dict(os.environ)
        for name, value in settings.get("env", {}).items():
            if value is None:
                environment.pop(name, None)
            else:
                environment[name] = resolve(value, root, str(compiler), {})
        saved = {}
        for step in settings["steps"]:
            prepare(step, manifest.parent, root)
            if "argv" in step:
                run(step, settings, root, str(compiler), saved, environment)


if __name__ == "__main__":
    main(*(Path(value).resolve() for value in sys.argv[1:]))
