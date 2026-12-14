# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check archive, producer identity and checksum boundaries without platform emulation."""

import argparse
import io
import json
from pathlib import Path
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/nightly"))
import package
from test_publish import candidate


class PackageTests(unittest.TestCase):
    def test_exact_archive_extracts_executable_bytes_and_licenses(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            archive = root / "compiler.tar.gz"
            with tarfile.open(archive, "w:gz") as output:
                for name in package.MEMBERS:
                    member = tarfile.TarInfo(name)
                    data = (name + " bytes").encode()
                    member.size = len(data)
                    member.mode = 0o755 if name == "wovec" else 0o644
                    output.addfile(member, io.BytesIO(data))
            target = root / "extracted"
            target.mkdir()
            compiler = package.extract(archive, target)
            self.assertEqual(compiler.read_bytes(), b"wovec bytes")
            self.assertEqual(compiler.stat().st_mode & 0o777, 0o755)
            self.assertEqual({path.name for path in target.iterdir()}, set(package.MEMBERS))

    def test_archive_wrong_mode_extra_member_and_symlink_are_refused(self):
        for fault in ("mode", "extra", "symlink"):
            with self.subTest(fault=fault), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                archive = root / "compiler.tar.gz"
                with tarfile.open(archive, "w:gz") as output:
                    names = (*package.MEMBERS, "../escape") if fault == "extra" else package.MEMBERS
                    for name in names:
                        member = tarfile.TarInfo(name)
                        member.mode = 0o755 if name == "wovec" else 0o644
                        if name == "wovec" and fault == "mode":
                            member.mode = 0o644
                        if name == "wovec" and fault == "symlink":
                            member.type = tarfile.SYMTYPE
                            member.linkname = "elsewhere"
                        output.addfile(member, io.BytesIO(b""))
                target = root / "extracted"
                target.mkdir()
                with self.assertRaises(ValueError):
                    package.extract(archive, target)
                self.assertFalse((root / "escape").exists())

    def test_gather_requires_same_exact_source_and_unchanged_artifact_bytes(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "input"
            source.mkdir()
            files = candidate(10)
            for name in package.PAYLOADS:
                (source / name).write_bytes(files[name])
                (source / (name + ".json")).write_bytes(package.json_bytes({
                    "commit": f"{10:040x}", "sha256": package.digest(files[name]),
                    "version": "wovec test" if name in package.ARCHIVES else None}))
            output = root / "output"
            package.assemble(source, output, f"{10:040x}", 10)
            actual = package.verify_set({name: (output / name).read_bytes() for name in package.FILES})
            self.assertEqual(actual["commit"], f"{10:040x}")
            self.assertEqual(actual["run_id"], 10)
            with self.assertRaisesRegex(ValueError, "provenance mismatch"):
                package.assemble(source, output, f"{11:040x}", 11)
            (source / package.PAYLOADS[0]).write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "provenance mismatch"):
                package.assemble(source, output, f"{10:040x}", 10)

    def test_anonymous_download_rejects_changed_manifest_and_wrong_publication(self):
        files = candidate(10)
        args = argparse.Namespace(repository="wove-lang/wove", platform="linux-x86_64",
            commit=f"{10:040x}", run_id=10, run_attempt=1, scratch=None, fixture=None)
        checksums = [files["SHA256SUMS"], candidate(20)["SHA256SUMS"]]
        def download(url, timeout):
            name = url.rsplit("/", 1)[1]
            self.assertTrue(url.startswith("https://github.com/wove-lang/wove/releases/download/nightly/"))
            return io.BytesIO(checksums.pop(0) if name == "SHA256SUMS" else files[name])
        with patch.object(package.urllib.request, "urlopen", side_effect=download):
            with self.assertRaisesRegex(ValueError, "changed during download"):
                package.anonymous(args)
        args.run_id = 20
        checksums[:] = [files["SHA256SUMS"]]
        with patch.object(package.urllib.request, "urlopen", side_effect=download):
            with self.assertRaisesRegex(ValueError, "not this scheduled publication"):
                package.anonymous(args)


if __name__ == "__main__":
    unittest.main()
