#!/usr/bin/env python3
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise complete checked caller refresh through a relocated installed compiler."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

NOTICE = b"fmt: skipped caller refresh; complete checked project unavailable\n"
SAVED = '(:callers (call-site "saved.wove" old 3))'
COPYRIGHT = '(:copyright "Copyright (c) 2026 wove contributors")'
LICENSE = '(:license "SPDX-License-Identifier: MIT OR Apache-2.0")'


# Materialize deliberately unformatted raw source with the normal module notices.
def source(path, body):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(f'(module fixture {COPYRIGHT} {LICENSE} {body})')


# Compare navigation forms independently of the renderer's whitespace choices.
def compact(path):
    return ' '.join(path.read_text().split())


# Run only the installed public command and require exact success streams.
def fmt(compiler, project, *arguments, skipped=False, environment=None, status=0):
    result = subprocess.run([str(compiler), 'fmt', *arguments], cwd=project,
                            env=environment, capture_output=True, timeout=90)
    assert result.returncode == status, (arguments, result.returncode, result.stderr)
    assert result.stdout == b'', result.stdout
    assert result.stderr == (NOTICE if skipped else b''), result.stderr


# Preserve bytes, identity, mode, and timestamps for no-change and exclusion assertions.
def snapshot(paths):
    return {p: (p.read_bytes(), p.stat().st_dev, p.stat().st_ino,
                p.stat().st_mode, p.stat().st_mtime_ns) for p in paths}


# Verify absence of compiler products and private formatter staging after each scenario.
def clean(project):
    assert not any(p.name.startswith(('.wovec-cache', '.wovec-fmt.')) for p in project.rglob('*'))


# Exercise independent roots, defining aliases, stale/empty refresh, and no-change publication.
def complete(compiler, root):
    project = root / 'complete'
    target = project / 'lib' / 'target.wove'
    entry, worker = project / 'a.wove', project / 'z.wove'
    doc = '(:doc `Keep "" and ``literal``.`)'
    note = r'(:note "Keep \\ and \" spelling.")'
    source(target, f'(fn target {doc} {SAVED} (params (x i32)) {note} '
                   '(returns i32) (body (return x))) '
                   f'(fn unused {SAVED} (params) (returns i32) (body (return 0i32)))'
                   + ''.join(f'(fn extra_{index} (params) (returns i32) (body (return 0i32)))'
                             for index in range(80)))
    source(entry, '(use wove-file "lib/target.wove" (only target)) '
                  '(fn main (params) (returns i32) (body (return (call target (call target 42i32)))))')
    source(worker, '(use wove-file "lib/target.wove" (only (as target renamed))) '
                   '(fn worker (params) (returns i32) (body (return (call renamed 42i32))))')
    os.chmod(target, 0o641)
    old = target.stat().st_ino
    # An open descriptor must keep the original bytes after atomic replacement.
    with target.open('rb') as original:
        before = original.read()
        fmt(compiler, project)
        original.seek(0)
        assert original.read() == before
    text = compact(target)
    assert '(:callers (call-site "a.wove" main 1) (call-site "a.wove" main 2) (call-site "z.wove" worker 1))' in text, text
    assert '(fn unused (:callers)' in text and 'saved.wove' not in text
    assert doc in target.read_text() and note in target.read_text()
    assert target.stat().st_ino != old and target.stat().st_mode & 0o777 == 0o641
    paths = (entry, worker, target)
    before = snapshot(paths)
    fmt(compiler, project)
    assert snapshot(paths) == before
    # Removing one independent caller updates the defining declaration and keeps source-order ordinals.
    source(worker, '(fn worker (params) (returns i32) (body (return 0i32)))')
    fmt(compiler, project)
    assert '"z.wove"' not in compact(target)
    clean(project)


# Establish the documented cc --check profile instead of the distinct binary build definitions.
def profiles(compiler, root):
    project = root / 'profiles'
    path = project / 'main.wove'
    source(path, '(fn target (params) (returns i32) (body (return 42i32))) '
                 f'(fn caller (:pragma (cfg (flag FROM_CC))) {SAVED} '
                 '(params) (returns i32) (body (return (call target)))) '
                 f'(fn binary (:pragma (cfg (flag FROM_BIN))) {SAVED} '
                 '(params) (returns i32) (body (return (call target))))')
    config = {'profiles': [{'name': 'default'}, {'name': 'chosen',
              'cc': {'defines': ['FROM_CC']},
              'build': {'default': {'defines': ['FROM_BIN']}}}]}
    (project / 'wovec.jsonc').write_text('// Copyright (c) 2026 wove contributors\n'
        '// SPDX-License-Identifier: MIT OR Apache-2.0\n' + json.dumps(config))
    fmt(compiler, project, '--profile', 'chosen')
    text = compact(path)
    assert '(:callers (call-site "main.wove" caller 1))' in text, text
    assert f'(fn binary (:pragma (cfg (flag FROM_BIN))) {SAVED}' in text, text
    assert '(call-site "main.wove" binary' not in text
    clean(project)


# Preserve callers while retaining raw formatting's success and exact publication behavior.
def skipped(compiler, root):
    # Resolution and body failures each invalidate the whole project refresh.
    for name, extra in [('missing', '(use wove-file "missing.wove" (only absent))'),
                        ('body', '(fn bad (params) (returns i32) (body (return (call absent))))')]:
        project = root / name
        path = project / 'main.wove'
        source(path, f'(fn kept {SAVED} (params) (returns i32) (body (return 42i32))) {extra}')
        fmt(compiler, project, skipped=True)
        assert SAVED in compact(path)
        before = snapshot((path,))
        fmt(compiler, project, skipped=True)
        assert snapshot((path,)) == before
        clean(project)
    # An explicit list does not prove that all callers have been discovered.
    project = root / 'partial'
    path, other = project / 'main.wove', project / 'other.wove'
    source(path, f'(fn kept {SAVED} (params) (returns i32) (body (return 42i32)))')
    source(other, '(fn unrelated (params) (returns i32) (body (return 0i32)))')
    before = snapshot((other,))
    fmt(compiler, project, 'main.wove', skipped=True)
    assert SAVED in compact(path) and snapshot((other,)) == before
    # No toolchain is required for raw formatting, and no host fallback authorizes a refresh.
    environment = dict(os.environ, CLANG=str(root / 'missing-clang'), PATH=str(root / 'no-tools'))
    fmt(compiler, project, skipped=True, environment=environment)
    assert SAVED in compact(path)
    # An import into an excluded directory stays resolvable but is outside the writable boundary.
    project = root / 'excluded'
    path, hidden = project / 'main.wove', project / 'hidden' / 'lib.wove'
    source(hidden, f'(fn target {SAVED} (params) (returns i32) (body (return 42i32)))')
    source(path, '(use wove-file "hidden/lib.wove" (only target)) '
                 f'(fn main {SAVED} (params) (returns i32) (body (return (call target))))')
    before = snapshot((hidden,))
    fmt(compiler, project, '--skip', 'hidden', skipped=True)
    assert SAVED in compact(path) and snapshot((hidden,)) == before
    clean(project)

    # An external imported definition cannot receive misleading metadata or widen the writable set.
    project = root / 'external'
    path, outside = project / 'main.wove', root / 'outside.wove'
    source(outside, f'(fn target {SAVED} (params) (returns i32) (body (return 42i32)))')
    source(path, '(use wove-file "../outside.wove" (only target)) '
                 f'(fn main {SAVED} (params) (returns i32) (body (return (call target))))')
    before = snapshot((outside,))
    fmt(compiler, project, skipped=True)
    assert SAVED in compact(path) and snapshot((outside,)) == before
    clean(project)


# Observe the public CLANG boundary, optionally changing one source after the graph has loaded.
def clang_recorder(root, project, mutate=False):
    real = shutil.which(os.environ.get('CLANG', 'clang'))
    assert real, 'the native-header test needs the configured Clang executable'
    journal, marker = root / (project.name + '-clang.jsonl'), root / (project.name + '-mutated')
    tool = root / (project.name + '-clang')
    tool.write_text(f'''#!{sys.executable}
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0
import json, os, sys
from pathlib import Path
# Record only public forwarded argv before replacing this observer process with Clang.
with Path({str(journal)!r}).open('a') as log:
    log.write(json.dumps(sys.argv[1:]) + '\\n')
# The selection dry-run precedes loading; a later native observation occurs during checking.
if {mutate!r} and '-###' not in sys.argv and not Path({str(marker)!r}).exists():
    Path({str(marker)!r}).touch()
    path = Path({str(project / 'main.wove')!r})
    path.write_bytes(path.read_bytes().replace(b'42i32', b'43i32'))
os.execv({real!r}, [{real!r}, *sys.argv[1:]])
''')
    tool.chmod(0o755)
    return tool, journal, marker


# Existing replacement rules apply when only generated metadata changes an already formatted source.
def publication(compiler, root):
    project = root / 'publication'
    path, alias = project / 'main.wove', root / 'hard-link.wove'
    source(path, f'(fn kept {SAVED} (params) (returns i32) (body (return 42i32)))')
    fmt(compiler, project, 'main.wove', skipped=True)
    alias.hardlink_to(path)
    before = snapshot((path, alias))
    result = subprocess.run([str(compiler), 'fmt'], cwd=project, capture_output=True, timeout=90)
    assert result.returncode == 1 and result.stdout == b'', result
    assert json.loads(result.stderr)['code'] == 65, result.stderr
    assert snapshot((path, alias)) == before
    alias.unlink()
    fmt(compiler, project)
    alias.hardlink_to(path)
    before = snapshot((path, alias))
    fmt(compiler, project)
    assert snapshot((path, alias)) == before
    clean(project)


# Same-size source changes during native checking invalidate all caller edits before publication.
def freshness(compiler, root):
    project = root / 'freshness'
    path = project / 'main.wove'
    source(path, '(use c-header "<unistd.h>" (only getpid (type Pid))) '
                 '(fn native (params) (returns Pid) (body (return (call getpid)))) '
                 f'(fn kept {SAVED} (params) (returns i32) (body (return 42i32)))')
    tool, journal, marker = clang_recorder(root, project, mutate=True)
    fmt(compiler, project, skipped=True, environment=dict(os.environ, CLANG=str(tool)))
    assert marker.exists() and journal.is_file()
    assert '43i32' in compact(path) and SAVED in compact(path)
    clean(project)


# An established ordinary native-header graph refreshes without producing any program artifacts.
def native(compiler, root, fixtures):
    project = root / 'native'
    path = project / 'main.wove'
    source(path, '(use c-header "<unistd.h>" (only getpid (type Pid))) '
                 '(fn helper (params) (returns Pid) (body (return (call getpid)))) '
                 '(fn caller (params) (returns Pid) (body (return (call helper))))')
    tool, journal, _ = clang_recorder(root, project)
    fmt(compiler, project, environment=dict(os.environ, CLANG=str(tool)))
    assert '(:callers (call-site "main.wove" caller 1))' in compact(path)
    observed = [json.loads(line) for line in journal.read_text().splitlines()]
    assert any('-###' in argv for argv in observed), observed
    assert any('-fsyntax-only' in argv or '-E' in argv for argv in observed), observed
    assert all('-###' in argv or '-c' not in argv for argv in observed), observed
    clean(project)
    # Existing valid native fixtures cover all three emission-dependent requirement predicates.
    for name, members in [('null-value', ('both.wove', 'project.wove', 'project.h')),
                          ('byte-snapshot', ('macro.wove', 'macro.h')),
                          ('fixed-operands', ('ordinary.wove', 'native.h'))]:
        project = root / ('late-' + name)
        project.mkdir()
        # Copy only this valid graph, avoiding unrelated negative fixture roots.
        for member in members:
            shutil.copyfile(fixtures / name / member, project / member)
        (project / 'wovec.jsonc').write_text('// Copyright (c) 2026 wove contributors\n'
            '// SPDX-License-Identifier: MIT OR Apache-2.0\n'
            '{"profiles":[{"name":"default","build":{"default":{"cflags":["-I."]}}}]}')
        path = project / members[0]
        path.write_text(path.read_text().replace('(fn main ', f'(fn main {SAVED} ', 1))
        fmt(compiler, project, skipped=True)
        assert SAVED in compact(path)
        clean(project)


# C23 wide integers must skip before the existing compile/link capability probe can launch.
def capability_link(compiler, root):
    project = root / 'wide-integers'
    path = project / 'main.wove'
    source(path, f'(fn wide {SAVED} (params (x i256)) (returns i256) (body (return x))) '
                 '(fn ordinary (params) (returns i32) (body (return 42i32)))')
    (project / 'wovec.jsonc').write_text('// Copyright (c) 2026 wove contributors\n'
        '// SPDX-License-Identifier: MIT OR Apache-2.0\n'
        '{"profiles":[{"name":"default","cc":{"cstd":"c23"}}]}')
    tool, journal, _ = clang_recorder(root, project)
    fmt(compiler, project, skipped=True, environment=dict(os.environ, CLANG=str(tool)))
    observed = [json.loads(line) for line in journal.read_text().splitlines()]
    assert len(observed) == 1 and '-###' in observed[0], observed
    assert '-std=c23' in observed[0], observed
    assert SAVED in compact(path)
    clean(project)


# Exercise an ambiguous frontend job through the ordinary single-executable CLANG interface.
def ambiguous(compiler, root):
    project = root / 'ambiguous'
    path = project / 'main.wove'
    source(path, f'(fn kept {SAVED} (params) (returns i32) (body (return 42i32)))')
    tool = root / 'ambiguous-clang'
    tool.write_text('#!/bin/sh\nprintf \' "clang" "-cc1" "-triple" "x86_64-unknown-linux-gnu"\\n "clang" "-cc1" "-triple" "aarch64-unknown-linux-gnu"\\n\' >&2\n')
    tool.chmod(0o755)
    fmt(compiler, project, skipped=True, environment=dict(os.environ, CLANG=str(tool)))
    assert SAVED in compact(path)
    clean(project)


# Relocate the compiler and keep every project and subprocess output inside one temporary test owner.
def main():
    fixtures = Path(__file__).resolve().parents[1]
    compiler = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix='wove-fmt-callers-') as temporary:
        root = Path(temporary)
        installed = root / 'wovec'
        shutil.copy2(compiler, installed)
        complete(installed, root)
        profiles(installed, root)
        skipped(installed, root)
        native(installed, root, fixtures)
        ambiguous(installed, root)
        capability_link(installed, root)
        publication(installed, root)
        freshness(installed, root)
    print('installed fmt checked project callers passed')


# Run the isolated installed-command contract when invoked by Make.
if __name__ == '__main__':
    main()
