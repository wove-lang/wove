# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Stage declared native fixture files and bounded, language-neutral source trees."""

import os
from pathlib import Path
import shutil
import stat


EXCLUDED_TREES = frozenset(('.git', 'build', '.wovec-cache', '__pycache__'))


# Compare canonical paths without accepting a sibling with the same textual prefix.
def inside(path, root):
    return path == root or root in path.parents


# Retain source identity and metadata without following a link or interpreting its contents.
def source_stamp(path):
    info = path.lstat()
    return info.st_dev, info.st_ino, info.st_mode, info.st_size, info.st_mtime_ns


# Validate one explicitly declared tree and its complete selected inventory before any staging writes.
def source_tree_plan(root, fixtures, destination, descriptor, declared):
    expected = {'tree', 'suffixes', 'max_files', 'max_bytes'}
    # Tree descriptors cannot silently combine unrelated file/link/raw-byte semantics.
    if set(descriptor) != expected or not isinstance(descriptor['tree'], str) or not descriptor['tree']:
        raise ValueError(f'invalid source tree descriptor for {destination}')
    suffixes = descriptor['suffixes']
    # Literal suffixes are data filters, not language parsers or recursive discovery expressions.
    if (not isinstance(suffixes, list) or not suffixes
            or any(not isinstance(suffix, str) or len(suffix) < 2 or not suffix.startswith('.')
                   or '/' in suffix or '\\' in suffix or '\0' in suffix for suffix in suffixes)):
        raise ValueError(f'invalid source tree suffixes for {destination}')
    # Both explicit budgets are required; bool is not an integer capacity in a manifest.
    if any(type(descriptor[key]) is not int or descriptor[key] <= 0 for key in ('max_files', 'max_bytes')):
        raise ValueError(f'invalid source tree budget for {destination}')
    workspace = root.resolve()
    spelling = Path(destination)
    target = (root / spelling).resolve()
    # A bulk tree belongs to one new workspace-relative directory and cannot replace prior data.
    if spelling.is_absolute() or '..' in spelling.parts or not inside(target, workspace) or target == workspace:
        raise ValueError(f'source tree destination escapes workspace: {destination}')
    # Explicit file/byte/link inputs cannot accidentally overwrite any part of a tree, in either order.
    for name in declared:
        other = (root / name).resolve()
        if name != destination and (inside(other, target) or inside(target, other)):
            raise ValueError(f'overlapping fixture destinations: {destination} and {name}')
    if target.exists() or target.is_symlink():
        raise ValueError(f'source tree destination already exists: {destination}')
    source_spelling = Path(descriptor['tree'])
    if source_spelling.is_absolute():
        raise ValueError('source tree root must be fixture-relative')
    supplied = fixtures.resolve(strict=True)
    # Resolve only the declared relative spelling, rejecting links in any of its components.
    for component in source_spelling.parts:
        supplied = supplied.parent if component == '..' else supplied / component
        if supplied.is_symlink():
            raise ValueError(f'source tree root is a symlink: {supplied}')
    source = supplied.resolve(strict=True)
    if not source.is_dir() or source.name in EXCLUDED_TREES:
        raise ValueError(f'invalid source tree boundary: {source}')
    if inside(source, target) or inside(target, source):
        raise ValueError('source and destination trees overlap')
    pending = [source]
    files = []
    total = 0
    # Walk only this declared root; metadata/build directories and all symlinks are never traversed.
    while pending:
        directory = pending.pop()
        with os.scandir(directory) as entries:
            children = sorted(entries, key=lambda entry: entry.name)
        for entry in children:
            if entry.name in EXCLUDED_TREES:
                continue
            path = Path(entry.path)
            info = entry.stat(follow_symlinks=False)
            if stat.S_ISLNK(info.st_mode):
                raise ValueError(f'symlink inside source tree: {path}')
            if stat.S_ISDIR(info.st_mode):
                pending.append(path)
                continue
            if not entry.name.endswith(tuple(suffixes)):
                continue
            if not stat.S_ISREG(info.st_mode):
                raise ValueError(f'non-regular source tree input: {path}')
            total += info.st_size
            if len(files) + 1 > descriptor['max_files'] or total > descriptor['max_bytes']:
                raise ValueError(f'source tree budget exceeded: {destination}')
            files.append((path, path.relative_to(source), source_stamp(path)))
    if not files:
        raise ValueError(f'source tree selects no files: {destination}')
    return source, target, sorted(files, key=lambda item: item[1]), descriptor['max_bytes']


# Copy only the preflighted regular source files, preserving bytes/modes and leaving source inputs intact.
def stage_source_tree(plan):
    source, target, files, budget = plan
    directories = {source: target}
    target.mkdir(parents=True)
    total = 0
    try:
        for origin, relative, before in files:
            if source_stamp(origin) != before:
                raise ValueError(f'source changed before staging: {origin}')
            destination = target / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(origin, destination, follow_symlinks=False)
            total += destination.stat().st_size
            if source_stamp(origin) != before or destination.stat().st_size != before[3] or total > budget:
                raise ValueError(f'source changed during staging: {origin}')
            parent = origin.parent
            while inside(parent, source):
                directories[parent] = target / parent.relative_to(source)
                if parent == source:
                    break
                parent = parent.parent
        # Apply directory modes only after children are complete, including read-only source directories.
        for origin, destination in sorted(directories.items(), key=lambda item: len(item[0].parts), reverse=True):
            shutil.copymode(origin, destination, follow_symlinks=False)
    except BaseException:
        # Only this newly created destination is owned here; prior workspace entries are never removed.
        shutil.rmtree(target, ignore_errors=True)
        raise


# Preserve explicit file/hex/link behavior and return the staged file spellings for query snapshots.
def stage_files(root, fixtures, entries):
    plans = {}
    staged = []
    # Validate all bulk trees before staging even an unrelated explicit file.
    for destination, source in entries.items():
        if isinstance(source, dict) and 'tree' in source:
            plans[destination] = source_tree_plan(root, fixtures, destination, source, entries)
    # Regular inputs retain their original ordering, bytes and default file-mode semantics.
    for destination, source in entries.items():
        path = root / destination
        path.parent.mkdir(parents=True, exist_ok=True)
        if destination in plans:
            stage_source_tree(plans[destination])
            staged.extend((Path(destination) / relative).as_posix()
                          for _, relative, _ in plans[destination][2])
        elif isinstance(source, dict):
            if 'hex' in source:
                path.write_bytes(bytes.fromhex(source['hex']))
            elif not {'hardlink', 'symlink'} & source.keys():
                raise ValueError(f'unknown native fixture data for {destination}')
        else:
            shutil.copyfile(fixtures / source, path)
        if destination not in plans:
            staged.append(destination)
    # Existing link descriptors still resolve only after all regular inputs have been staged.
    for destination, source in entries.items():
        if isinstance(source, dict) and 'hardlink' in source:
            os.link(root / source['hardlink'], root / destination)
        elif isinstance(source, dict) and 'symlink' in source:
            (root / destination).symlink_to(source['symlink'])
    return tuple(staged)
