# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run external command and filesystem recipes through a relocated compiler."""

import argparse
import json
import os
from pathlib import Path
import shutil
import shlex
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
def stage_files(root, files, fixtures, compiler='', saved=None):
    # All paths belong to this recipe's temporary owner, including explicit parent siblings.
    for name, entry in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        # Preserve the defining directory for fixture profiles with relative library paths.
        if 'symlink' in entry:
            path.symlink_to(fixtures / entry['symlink'])
            continue
        # Deferred hard links retain the original file's descriptor identity.
        if 'hardlink' in entry:
            continue
        data = recipe_bytes({'file': entry['file']} if 'file' in entry else entry['text'], fixtures)
        # Literal marker counts and values are external data, independent of source syntax.
        for marker, replacement in entry.get('replace', {}).items():
            needle = marker.encode()
            assert data.count(needle) == replacement['count'], (name, marker)
            data = data.replace(needle, str(resolve(replacement['value'], root, compiler, saved or {})).encode())
        path.write_bytes(data)
        path.chmod(entry.get('mode', 0o600))
    # Build aliases only after the full set of regular files exists.
    for name, entry in files.items():
        # A hard link has the same initial bytes and native metadata as its owner.
        if 'hardlink' in entry:
            os.link(root / entry['hardlink'], root / name)


# Retain an uninterpreted delimited table under manifest-selected key and value columns.
def table_value(data, layout):
    result = {}
    # Explicit extents reject malformed or duplicate observations instead of silently dropping them.
    for line in data.decode().splitlines():
        fields = line.split('\t')
        assert len(fields) == layout['columns'], (layout, fields)
        parent = result
        # Key columns form ordinary nested dictionaries without assigning domain-specific meaning.
        for column in layout['keys'][:-1]:
            parent = parent.setdefault(fields[column], {})
        key = fields[layout['keys'][-1]]
        assert key not in parent, (layout, fields)
        parent[key] = fields[layout['value']]
    return result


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


# Execute an external command phase and compare only manifest-owned host observations.
def check_step(compiler, fixtures, root, workspace, case, step, before, opened, env, saved):
    label = step.get('id', case['label'])
    program = str(resolve(step.get('program', str(compiler)), root, str(compiler), saved))
    arguments = [str(resolve(word, root, str(compiler), saved)) for word in step['argv']]
    result = subprocess.run([program, *arguments], cwd=root, env=env,
                            capture_output=True, timeout=step.get('timeout', 90))
    expected = step['expect']
    assert result.returncode == expected['exit'], (label, result)
    parsed = None
    # Structured and byte comparisons are symmetric for both captured streams.
    for stream in ('stdout', 'stderr'):
        raw = getattr(result, stream)
        value = None
        checks = None
        # JSON pointers and delimited columns are external data formats, never source inspection.
        if stream + '_json' in expected:
            assert raw.endswith(b'\n'), (label, stream, raw)
            value = json.loads(raw)
            checks = expected[stream + '_json']
        elif stream + '_tsv' in expected:
            assert raw.endswith(b'\n'), (label, stream, raw)
            layout = expected[stream + '_tsv']
            value = table_value(raw, layout)
            checks = layout.get('checks', [])
        elif stream in expected or stream + '_contains' not in expected:
            assert raw == recipe_bytes(expected.get(stream, ''), fixtures).replace(b'{project}', os.fsencode(root.resolve())), (label, stream, raw)
        # Retain the recipe phase and stream when a structured assertion fails.
        if checks is not None:
            try:
                check_json(value, checks, root.resolve(), str(compiler), saved)
            except AssertionError as error:
                raise AssertionError((label, stream, error)) from error
        # A substring expectation can accompany an exact or structured comparison.
        if stream + '_contains' in expected:
            assert str(resolve(expected[stream + '_contains'], root, str(compiler), saved)).encode() in raw, (label, stream, raw)
        # Saved observations are explicit phase data for later comparisons and substitutions.
        if stream == 'stdout':
            parsed = value
    # Whole-file expectations keep language assertions in external fixture bytes.
    for name, value in expected.get('files', {}).items():
        assert (root / name).read_bytes() == recipe_bytes(value, fixtures), (label, name)
    # No-change contracts include inode identity and nanosecond timestamps.
    for name in expected.get('unchanged', []):
        assert snapshot(root / name) == before[name], (label, name)
    # Publication contracts distinguish replacement from in-place truncation.
    for name in expected.get('inode_changed', []):
        assert snapshot(root / name)[1:3] != before[name][1:3], (label, name)
    # Mode expectations are independent from changing source bytes.
    for name, mode in expected.get('modes', {}).items():
        assert (root / name).stat().st_mode & 0o777 == mode, (label, name)
    # Previously opened descriptors must still expose the original complete bytes.
    for name, stream in opened.items():
        stream.seek(0)
        assert stream.read() == before[name][0], (label, name)
    # Artifact exclusions use ordinary filesystem glob patterns from the recipe.
    for pattern in expected.get('absent_globs', []):
        assert not list(root.rglob(pattern)), (label, pattern)
    # Record and mutation witnesses remain outside the formatter's source directory.
    if 'calls' in expected:
        journal = workspace / 'calls.jsonl'
        calls = [json.loads(line) for line in journal.read_text().splitlines()] if journal.exists() else []
        check_calls(calls, expected['calls'])
    # A declared tool mutation must fire before its expected file comparison counts.
    if case.get('tool', {}).get('rewrite'):
        assert (workspace / 'rewritten').exists(), label
    # File creation and configuration observations must fire rather than merely skip work.
    if case.get('tool', {}).get('write'):
        assert (workspace / 'written').exists(), label
    # Only explicitly named phases publish structured observations to following phases.
    if 'id' in step:
        saved[step['id']] = parsed


# Execute one independent recipe and close retained descriptors after every phase.
def check_case(compiler, fixtures, case, values=None):
    # A sibling project directory lets fixture imports exercise external writable boundaries.
    with TemporaryDirectory(prefix='native-host-recipe-') as temporary:
        workspace = Path(temporary).resolve()
        root = workspace / 'project'
        root.mkdir()
        saved = dict(values or {})
        stage_files(root, case['files'], fixtures, str(compiler), saved)
        before = {name: snapshot(root / name) for name in case['files']}
        opened = {name: (root / name).open('rb') for name in case.get('open_read', [])}
        env = dict(os.environ)
        # Environment substitutions refer only to the current isolated workspace.
        for name, value in case.get('environment', {}).items():
            env[name] = value.replace('{workspace}', str(workspace))
        # Optional tool observations are generic argv or filesystem recipes.
        if 'tool' in case:
            stage_tool(workspace, env, case['tool'], fixtures)
        # Legacy single-command cases and explicit phase lists share the same comparison path.
        try:
            # External shell recipes reuse the shared phase/result comparison path.
            if 'script' in case:
                native = shutil.which(os.environ.get('WOVE_TEST_CLANG', os.environ.get('CLANG', 'clang')))
                assert native
                env.update({'WOVE_RECIPE_COMPILER': str(compiler), 'WOVE_RECIPE_PYTHON': sys.executable,
                            'WOVE_RECIPE_ACTIONS': str(Path(__file__).with_name('host_actions.py')),
                            'WOVE_RECIPE_FIXTURES': str(fixtures),
                            'WOVE_RECIPE_NATIVE_PREFIX': json.dumps([str(Path(native).resolve()),
                                *case.get('native_prefix', []), *shlex.split(os.environ.get('WOVE_TEST_CFLAGS', ''))])})
                step = {**case, 'program': 'sh', 'argv': [str(fixtures / case['script'])]}
                check_step(compiler, fixtures, root, workspace, case, step, before, opened, env, saved)
            else:
                # Existing explicit phases and legacy commands preserve their shared saved values.
                for step in case.get('steps', [case]):
                    if 'steps' in case:
                        stage_files(root, step.get('files', {}), fixtures, str(compiler), saved)
                    check_step(compiler, fixtures, root, workspace, case, step, before, opened, env, saved)
        finally:
            # Close every retained descriptor before temporary cleanup removes its paths.
            for stream in opened.values():
                stream.close()


# Run every external case with one relocated installed compiler and explicit bound values.
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('compiler', type=Path)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--value', nargs=2, action='append', default=[])
    parser.add_argument('--case', action='append', default=[], dest='selected')
    options = parser.parse_args()
    manifest = options.manifest.resolve()
    # The shared runner owns only relocation, staging and declared host observations.
    with TemporaryDirectory(prefix='native-host-installed-') as temporary:
        installed = Path(temporary) / 'wovec'
        shutil.copy2(options.compiler, installed)
        # Cases never share mutable filesystem state.
        specification = read_recipe(manifest)
        assert set(options.selected) <= {case['label'] for case in specification['cases']}, options.selected
        for case in specification['cases']:
            # Platform guards and common staged files remain explicit external data.
            if case.get('platform', sys.platform) == sys.platform and (not options.selected or case['label'] in options.selected):
                prepared = {**case, 'files': {**specification.get('files', {}), **case.get('files', {})}}
                check_case(installed, manifest.parent, prepared, dict(options.value))
    print(f"{manifest.name}: host recipes passed")


# Keep import of this common host recipe side-effect free.
if __name__ == '__main__':
    main()
