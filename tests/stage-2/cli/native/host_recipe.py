# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run external command and filesystem recipes through a relocated compiler."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Reuse generic JSON/byte-anchor comparisons; all query semantics remain external data.
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "support"))
from json_assertions import resolve, check_json


# Read a JSON manifest with optional full-line notices or comments.
def read_recipe(path):
    return json.loads('\n'.join(line for line in path.read_text().splitlines()
                               if not line.lstrip().startswith('//')))


# Resolve literal or external expected bytes without newline conversion.
def recipe_bytes(value, fixtures):
    return (fixtures / value['file']).read_bytes() if isinstance(value, dict) else value.encode()


# Capture exact content, native identity, mode, and modification time.
def snapshot(path):
    stamp = path.stat()
    return path.read_bytes(), stamp.st_dev, stamp.st_ino, stamp.st_mode, stamp.st_mtime_ns


# Check generic recorded argument contracts supplied by the case manifest.
def check_calls(calls, expected):
    # Exact counts distinguish absent work from an unobserved subprocess.
    if 'count' in expected:
        assert len(calls) == expected['count'], (expected, calls)
    # Every action must match at least one permitted argument combination.
    for call in calls:
        assert any(all(word in call for word in option) for option in expected['all_any']), (expected, calls)
    # Required observations each name a conjunction of complete argv words.
    for words in expected.get('any_all', []):
        assert any(all(word in call for word in words) for call in calls), (words, calls)


# Stage ordinary files first so hard links may refer to any supplied destination.
def stage_files(root, files, fixtures):
    # All paths belong to this recipe's temporary owner, including explicit parent siblings.
    for name, entry in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        # Deferred hard links retain the original file's descriptor identity.
        if 'hardlink' in entry:
            continue
        path.write_bytes((fixtures / entry['file']).read_bytes())
        path.chmod(entry.get('mode', 0o600))
    # Build aliases only after the full set of regular files exists.
    for name, entry in files.items():
        # A hard link has the same initial bytes and native metadata as its owner.
        if 'hardlink' in entry:
            os.link(root / entry['hardlink'], root / name)


# Configure the shared observation proxy without embedding case code or language facts.
def stage_tool(workspace, compiler_environment, options, fixtures):
    script = Path(__file__).with_name('recipe_tool.py').read_text().splitlines(keepends=True)
    proxy = workspace / 'tool'
    proxy.write_text(f'#!{sys.executable}\n' + ''.join(script[1:]))
    proxy.chmod(0o700)
    program = shutil.which(compiler_environment.get('CLANG', compiler_environment.get('WOVE_TEST_CLANG', 'clang')))
    assert program, 'configured compiler executable was not found'
    prepared = dict(options)
    # Payload files stay outside the command's discovered source inventory until the declared tool boundary.
    if 'write' in prepared:
        prepared['write'] = {**prepared['write'], 'hex': (fixtures / prepared['write']['file']).read_bytes().hex()}
        del prepared['write']['file']
    # Synthetic native responses may name an executable staged in this isolated workspace.
    if 'response' in prepared:
        prepared['response'] = {name: value.replace('{workspace}', str(workspace))
                                if isinstance(value, str) else value
                                for name, value in prepared['response'].items()}
    (workspace / 'tool.json').write_text(json.dumps({'program': program, **prepared}))
    compiler_environment['CLANG'] = str(proxy)


# Execute one independent recipe and compare only its data-declared host contracts.
def check_case(compiler, fixtures, case):
    # A sibling project directory lets fixture imports exercise external writable boundaries.
    with TemporaryDirectory(prefix='native-host-recipe-') as temporary:
        workspace = Path(temporary)
        root = workspace / 'project'
        root.mkdir()
        stage_files(root, case['files'], fixtures)
        before = {name: snapshot(root / name) for name in case['files']}
        opened = {name: (root / name).open('rb') for name in case.get('open_read', [])}
        env = dict(os.environ)
        # Environment substitutions refer only to the current isolated workspace.
        for name, value in case.get('environment', {}).items():
            env[name] = value.replace('{workspace}', str(workspace))
        # Optional tool observations are generic argv or filesystem recipes.
        if 'tool' in case:
            stage_tool(workspace, env, case['tool'], fixtures)
        # Descriptors close even when a subprocess or expectation fails.
        try:
            arguments = [str(resolve(word, root, str(compiler), {})) for word in case['argv']]
            result = subprocess.run([str(compiler), *arguments], cwd=root, env=env,
                                    capture_output=True, timeout=90)
            expected = case['expect']
            assert result.returncode == expected['exit'], (case['label'], result)
            # JSON pointers tolerate request-owned paths/hashes without weakening other byte contracts.
            if 'stdout_json' in expected:
                assert result.stdout.endswith(b'\n'), (case['label'], result.stdout)
                try:
                    check_json(json.loads(result.stdout), expected['stdout_json'], root.resolve(), str(compiler), {})
                except AssertionError as error:
                    raise AssertionError((case['label'], error)) from error
            else:
                assert result.stdout == recipe_bytes(expected.get('stdout', ''), fixtures).replace(b'{project}', os.fsencode(root.resolve())), (case['label'], result.stdout)
            assert result.stderr == recipe_bytes(expected.get('stderr', ''), fixtures).replace(b'{project}', os.fsencode(root.resolve())), (case['label'], result.stderr)
            # Whole-file expectations keep language assertions in external fixture bytes.
            for name, value in expected.get('files', {}).items():
                assert (root / name).read_bytes() == recipe_bytes(value, fixtures), (case['label'], name)
            # No-change contracts include inode identity and nanosecond timestamps.
            for name in expected.get('unchanged', []):
                assert snapshot(root / name) == before[name], (case['label'], name)
            # Publication contracts distinguish replacement from in-place truncation.
            for name in expected.get('inode_changed', []):
                assert snapshot(root / name)[1:3] != before[name][1:3], (case['label'], name)
            # Mode expectations are independent from changing source bytes.
            for name, mode in expected.get('modes', {}).items():
                assert (root / name).stat().st_mode & 0o777 == mode, (case['label'], name)
            # Previously opened descriptors must still expose the original complete bytes.
            for name, stream in opened.items():
                assert stream.read() == before[name][0], (case['label'], name)
            # Artifact exclusions use ordinary filesystem glob patterns from the recipe.
            for pattern in expected.get('absent_globs', []):
                assert not list(root.rglob(pattern)), (case['label'], pattern)
            # Record and mutation witnesses remain outside the formatter's source directory.
            if 'calls' in expected:
                journal = workspace / 'calls.jsonl'
                calls = [json.loads(line) for line in journal.read_text().splitlines()] if journal.exists() else []
                check_calls(calls, expected['calls'])
            # A declared tool mutation must actually happen before its expected file comparison counts.
            if case.get('tool', {}).get('rewrite'):
                assert (workspace / 'rewritten').exists(), case['label']
            # File-creation and configuration-write observations must fire rather than merely produce an expected skip.
            if case.get('tool', {}).get('write'):
                assert (workspace / 'written').exists(), case['label']
        finally:
            # Close every retained descriptor before temporary cleanup removes its paths.
            for stream in opened.values():
                stream.close()


# Run every external case with one relocated installed compiler.
def main():
    compiler, manifest = map(Path, sys.argv[1:])
    manifest = manifest.resolve()
    # The shared runner owns only relocation, staging and declared host observations.
    with TemporaryDirectory(prefix='native-host-installed-') as temporary:
        installed = Path(temporary) / 'wovec'
        shutil.copy2(compiler, installed)
        # Cases never share mutable filesystem state.
        for case in read_recipe(manifest)['cases']:
            check_case(installed, manifest.parent, case)
    print(f"{manifest.name}: host recipes passed")


# Keep import of this common host recipe side-effect free.
if __name__ == '__main__':
    main()
