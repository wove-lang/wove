# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise generic fixture staging without a compiler or language parser."""

import copy
import os
from pathlib import Path
import stat
from tempfile import TemporaryDirectory
import unittest

from staging import stage_files


# Observe content, identity and permission bits without following test-created symbolic links.
def snapshot(root):
    return {path.relative_to(root).as_posix(): (path.lstat().st_dev, path.lstat().st_ino,
            path.lstat().st_mode, path.lstat().st_mtime_ns,
            path.read_bytes() if path.is_file() and not path.is_symlink() else None)
            for path in root.rglob('*')}


class StagingTests(unittest.TestCase):
    def setUp(self):
        self.temporary = TemporaryDirectory(prefix='native-staging-')
        self.addCleanup(self.temporary.cleanup)
        self.base = Path(self.temporary.name)
        self.fixtures = self.base / 'fixtures'
        self.root = self.base / 'workspace'
        self.fixtures.mkdir()
        self.root.mkdir()
        self.source = self.fixtures / 'source'
        self.source.mkdir()
        (self.source / 'nested').mkdir(mode=0o750)
        (self.source / 'one.alpha').write_bytes(b'one\0\xff')
        (self.source / 'one.alpha').chmod(0o640)
        (self.source / 'nested/two.beta').write_bytes(b'two\r\n')
        (self.source / 'nested/two.beta').chmod(0o755)
        self.descriptor = {'tree': 'source', 'suffixes': ['.alpha', '.beta'], 'max_files': 4, 'max_bytes': 64}

    def stage(self, descriptor=None, destination='inputs', extra=None):
        entries = {destination: self.descriptor if descriptor is None else descriptor, **(extra or {})}
        stage_files(self.root, self.fixtures, entries)
        return self.root / destination

    def test_selected_bytes_modes_directories_and_source_integrity(self):
        (self.source / 'ignored.txt').write_bytes(b'not a source input')
        for name in ('.git', 'build', '.wovec-cache', '__pycache__'):
            (self.source / name).mkdir()
            (self.source / name / 'excluded.alpha').write_bytes(b'not staged')
        before = snapshot(self.source)
        target = self.stage()
        self.assertEqual({p.relative_to(target).as_posix() for p in target.rglob('*')},
                         {'one.alpha', 'nested', 'nested/two.beta'})
        for name in ('one.alpha', 'nested/two.beta'):
            self.assertEqual((target / name).read_bytes(), (self.source / name).read_bytes())
            self.assertEqual(stat.S_IMODE((target / name).stat().st_mode),
                             stat.S_IMODE((self.source / name).stat().st_mode))
            self.assertNotEqual((target / name).stat().st_ino, (self.source / name).stat().st_ino)
        self.assertEqual(stat.S_IMODE((target / 'nested').stat().st_mode), 0o750)
        self.assertEqual(snapshot(self.source), before)

    def test_future_source_file_needs_no_descriptor_change(self):
        first = self.stage(destination='first')
        self.assertFalse((first / 'new.alpha').exists())
        (self.source / 'new.alpha').write_bytes(b'ordinary new dependency')
        descriptor = copy.deepcopy(self.descriptor)
        second = self.stage(descriptor, destination='second')
        self.assertEqual((second / 'new.alpha').read_bytes(), b'ordinary new dependency')
        self.assertEqual(descriptor, self.descriptor)

    def test_exact_budgets_and_one_short_reject_before_staging(self):
        size = sum(path.stat().st_size for path in self.source.rglob('*') if path.is_file())
        exact = {**self.descriptor, 'max_files': 2, 'max_bytes': size}
        self.stage(exact)
        for key, value in (('max_files', 1), ('max_bytes', size - 1)):
            descriptor = {**exact, key: value}
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, 'budget exceeded'):
                self.stage(descriptor, destination=key, extra={'prior.bin': {'hex': '00ff'}})
            self.assertFalse((self.root / key).exists())
            self.assertFalse((self.root / 'prior.bin').exists())

    def test_invalid_descriptors_and_empty_selection(self):
        variants = [dict(self.descriptor, extra=True), dict(self.descriptor, hex='00'),
                    dict(self.descriptor, suffixes=[]), dict(self.descriptor, suffixes=['../alpha']),
                    dict(self.descriptor, max_files=True), dict(self.descriptor, max_bytes=0),
                    {key: value for key, value in self.descriptor.items() if key != 'max_files'},
                    dict(self.descriptor, suffixes=['.absent'])]
        for descriptor in variants:
            with self.subTest(descriptor=descriptor), self.assertRaises(ValueError):
                self.stage(descriptor)
            self.assertFalse((self.root / 'inputs').exists())

    def test_source_roots_cannot_be_files_or_artifact_trees(self):
        for source in ('source/one.alpha', 'build'):
            if source == 'build':
                (self.fixtures / source).mkdir()
            with self.subTest(source=source), self.assertRaisesRegex(ValueError, 'boundary'):
                self.stage(dict(self.descriptor, tree=source))
        with self.assertRaises(FileNotFoundError):
            self.stage(dict(self.descriptor, tree='absent'))

    def test_root_directory_and_file_symlinks_are_rejected(self):
        external = self.base / 'external'
        external.mkdir()
        (external / 'outside.alpha').write_bytes(b'outside declared source')
        before = snapshot(external)
        for name, origin, descriptor in [
                ('root-link', self.source, dict(self.descriptor, tree='root-link')),
                ('source/directory-link', external, self.descriptor),
                ('source/file-link.alpha', external / 'outside.alpha', self.descriptor)]:
            link = self.fixtures / name
            link.symlink_to(origin)
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'symlink'):
                self.stage(descriptor)
            self.assertFalse((self.root / 'inputs').exists())
            link.unlink()
        self.assertEqual(snapshot(external), before)

    def test_symlink_in_source_root_spelling_cannot_redirect(self):
        external = self.base / 'external'
        (external / 'subdir').mkdir(parents=True)
        (external / 'subdir/one.alpha').write_bytes(b'outside declared source')
        (self.fixtures / 'alias').symlink_to(external, target_is_directory=True)
        before = snapshot(external)
        with self.assertRaisesRegex(ValueError, 'symlink'):
            self.stage(dict(self.descriptor, tree='alias/subdir'))
        self.assertEqual(snapshot(external), before)
        self.assertFalse((self.root / 'inputs').exists())

    def test_destination_boundaries_existing_entries_and_overlaps(self):
        for name in ('../escape', '.', str(self.base / 'absolute')):
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'destination'):
                self.stage(destination=name)
        (self.root / 'inputs').mkdir()
        with self.assertRaisesRegex(ValueError, 'already exists'):
            self.stage()
        (self.root / 'inputs').rmdir()
        for entries in [
                {'inputs': self.descriptor, 'inputs/explicit.alpha': {'hex': '00'}},
                {'inputs/explicit.alpha': {'hex': '00'}, 'inputs': self.descriptor},
                {'inputs': self.descriptor, 'inputs/nested': self.descriptor}]:
            with self.subTest(entries=entries), self.assertRaisesRegex(ValueError, 'overlapping'):
                stage_files(self.root, self.fixtures, entries)
            self.assertEqual(list(self.root.iterdir()), [])

    def test_destination_symlink_cannot_escape_workspace(self):
        outside = self.base / 'outside'
        outside.mkdir()
        (self.root / 'alias').symlink_to(outside, target_is_directory=True)
        with self.assertRaisesRegex(ValueError, 'escapes workspace'):
            self.stage(destination='alias/inputs')
        self.assertEqual(list(outside.iterdir()), [])

    def test_tree_can_share_explicit_inputs_and_deferred_links(self):
        (self.fixtures / 'header.data').write_bytes(b'opaque explicit fixture')
        entries = {'inputs': self.descriptor, 'header.data': 'header.data', 'raw': {'hex': '00ff'},
                   'hard': {'hardlink': 'inputs/one.alpha'},
                   'symbolic': {'symlink': 'inputs/nested/two.beta'}}
        source_before = snapshot(self.source)
        staged = stage_files(self.root, self.fixtures, entries)
        self.assertEqual(set(staged), {'inputs/one.alpha', 'inputs/nested/two.beta',
                                      'header.data', 'raw', 'hard', 'symbolic'})
        self.assertTrue(all((self.root / name).is_file() for name in staged))
        self.assertEqual((self.root / 'header.data').read_bytes(), b'opaque explicit fixture')
        self.assertEqual((self.root / 'raw').read_bytes(), b'\0\xff')
        self.assertEqual((self.root / 'hard').stat().st_ino, (self.root / 'inputs/one.alpha').stat().st_ino)
        self.assertEqual(os.readlink(self.root / 'symbolic'), 'inputs/nested/two.beta')
        (self.root / 'hard').write_bytes(b'fixture-owned mutation')
        self.assertEqual(snapshot(self.source), source_before)

    def test_matching_nonregular_source_is_not_opened(self):
        os.mkfifo(self.source / 'pipe.alpha')
        with self.assertRaisesRegex(ValueError, 'non-regular'):
            self.stage()
        self.assertFalse((self.root / 'inputs').exists())

    def test_absolute_roots_and_overlapping_source_destination_reject(self):
        with self.assertRaisesRegex(ValueError, 'fixture-relative'):
            self.stage(dict(self.descriptor, tree=str(self.source)))
        with self.assertRaisesRegex(ValueError, 'trees overlap'):
            self.stage(dict(self.descriptor, tree='../workspace'))
        self.assertEqual(list(self.root.iterdir()), [])

    def test_unrelated_parent_names_do_not_expand_source_boundary(self):
        fixtures = self.base / 'build' / 'fixtures'
        source = fixtures / 'source'
        source.mkdir(parents=True)
        (source / 'one.alpha').write_bytes(b'explicit source only')
        (fixtures.parent / 'output.alpha').write_bytes(b'undeclared build output')
        stage_files(self.root, fixtures, {'inputs': self.descriptor})
        self.assertEqual((self.root / 'inputs/one.alpha').read_bytes(), b'explicit source only')
        self.assertFalse((self.root / 'inputs/output.alpha').exists())

    def test_explicit_file_raw_bytes_and_deferred_links_keep_defaults(self):
        (self.fixtures / 'payload').write_bytes(b'original\r\n\0')
        entries = {'file': 'payload', 'raw': {'hex': '00ff0d0a'},
                   'hard': {'hardlink': 'file'}, 'symbolic': {'symlink': 'file'}}
        before = snapshot(self.fixtures)
        stage_files(self.root, self.fixtures, entries)
        self.assertEqual((self.root / 'file').read_bytes(), b'original\r\n\0')
        self.assertEqual((self.root / 'raw').read_bytes(), bytes.fromhex('00ff0d0a'))
        self.assertEqual((self.root / 'hard').stat().st_ino, (self.root / 'file').stat().st_ino)
        self.assertEqual(os.readlink(self.root / 'symbolic'), 'file')
        self.assertEqual(snapshot(self.fixtures), before)


if __name__ == '__main__':
    unittest.main()
