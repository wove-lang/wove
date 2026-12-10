# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Shared host operations for external shell recipes and manifest-owned assertions."""

import json
import os
from pathlib import Path
import re
import stat
import sys

from check import check_tool_calls
from host_recipe import read_recipe

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / 'support'))
from json_assertions import check_json


# Substitute saved host values in regex contracts without treating them as pattern syntax.
def patterns(value, saved):
    # Recipe dictionaries include regex keys as well as ordinary values.
    if isinstance(value, dict):
        return {patterns(key, saved): patterns(item, saved) for key, item in value.items()}
    # Lists preserve the fixture's exact argument boundaries.
    if isinstance(value, list):
        return [patterns(item, saved) for item in value]
    # Only explicitly named host placeholders may change.
    if isinstance(value, str):
        for name, item in saved.items():
            value = value.replace('{' + name + '}', re.escape(item))
    return value


# Capture complete published identities and bytes while excluding directory timestamps.
def snapshot(specification):
    root = Path.cwd()
    paths = {root / name for name in specification.get('paths', [])}
    # A recipe selects finite filesystem roots; descendants never follow symlink directories.
    for pattern in specification.get('globs', []):
        for path in root.glob(pattern):
            paths.add(path)
            if path.is_dir() and not path.is_symlink():
                paths.update(path.rglob('*'))
    result = {}
    # lstat keeps a rejected symlink's target outside the snapshot owner.
    for path in sorted(paths):
        info = path.lstat()
        content = path.read_bytes().hex() if stat.S_ISREG(info.st_mode) else None
        link = os.readlink(path) if stat.S_ISLNK(info.st_mode) else None
        result[str(path.relative_to(root))] = [info.st_dev, info.st_ino, info.st_mode, content, link]
    return result


# Observe LF-framed JSON records together with tool text and its final trailing portion.
def jsonl_with_text(raw):
    assert not raw or raw.endswith(b'\n'), raw
    records, text, trailer = [], [], []
    # Keep tool text available to external assertions without hiding malformed JSON records.
    for line in raw.splitlines(keepends=True):
        try:
            record = json.loads(line)
        except json.JSONDecodeError:
            # A JSON-looking line must remain a framing or serialization failure.
            if line.lstrip().startswith((b'{', b'[')):
                raise
            text.append(line)
            trailer.append(line)
        else:
            records.append(record)
            trailer.clear()
    return {'records': records, 'text': b''.join(text).decode(),
            'trailer': b''.join(trailer).decode()}


# Dispatch generic host work; command lines, paths and expected facts stay in recipes.
def main():
    action, *arguments = sys.argv[1:]
    # The configured tool's complete prefix stays distinct from shell argument splitting.
    if action == '--native':
        prefix = json.loads(os.environ['WOVE_RECIPE_NATIVE_PREFIX'])
        os.execv(prefix[0], [*prefix, *arguments])
    # Resolve a filesystem operand from data-selected argv observations.
    elif action == '--argv-path':
        rule = read_recipe(Path(arguments[0]))
        calls = [json.loads(line) for line in Path(os.environ['WOVE_CLANG_LOG']).read_text().splitlines()]
        selected = [call for call in calls if all(word in call for word in rule.get('all', []))
                    and all(word not in call for word in rule.get('none', []))]
        path = Path(selected[-1][selected[-1].index(rule['after']) + 1])
        for _ in range(rule.get('parents', 0)):
            path = path.parent
        print(path)
    # Host strings are serialized once before assertions consume them as saved values.
    elif action == '--values':
        destination, *pairs = arguments
        assert len(pairs) % 2 == 0
        Path(destination).write_text(json.dumps(dict(zip(pairs[::2], pairs[1::2], strict=True))))
    # Existing shared call matching owns counts, ordered argv and external call groups.
    elif action == '--calls':
        specification = read_recipe(Path(arguments[0]))
        saved = json.loads(Path(arguments[1]).read_text()) if len(arguments) > 1 else {}
        check_tool_calls(Path.cwd(), patterns(specification, saved), Path(arguments[0]).resolve().parent)
    # JSON pointer comparisons retain their existing shared meaning.
    elif action == '--json':
        path, specification = map(Path, arguments[:2])
        rules = read_recipe(specification)
        # A mixed stream retains its unstructured tool suffix as separate observable data.
        if rules.get('format') == 'jsonl-with-text':
            value = jsonl_with_text(path.read_bytes())
        else:
            value = ([json.loads(line) for line in path.read_text().splitlines()]
                     if rules.get('format') == 'jsonl' else json.loads(path.read_text()))
        check_json(value, rules['checks'], Path.cwd(), os.environ['WOVE_RECIPE_COMPILER'], {})
    # Whole-tree snapshots are data-selected and compare exact bytes and native identities.
    elif action == '--snapshot':
        specification, destination = map(Path, arguments)
        destination.write_text(json.dumps(snapshot(read_recipe(specification)), sort_keys=True))
    else:
        raise ValueError(action)


# Shared host helpers have no action when imported by other orchestration.
if __name__ == '__main__':
    main()
