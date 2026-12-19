# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Exercise complete/partial nightly transactions against an isolated in-memory transport."""

import copy
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/nightly"))
import package
import publish


# Build a complete local release identity; payload bytes stay opaque to the writer.
def candidate(run, attempt=1):
    files = {name: f"{name} run {run}".encode() for name in package.PAYLOADS}
    facts = {"commit": f"{run:040x}", "run_id": run, "run_attempt": attempt,
        "versions": {name: f"wovec version-{run}" for name in package.ARCHIVES},
        "sha256": {name: package.digest(data) for name, data in files.items()}}
    files["provenance.json"] = package.json_bytes(facts)
    files["SHA256SUMS"] = "".join(f"{package.digest(files[name])}  {name}\n" for name in package.FILES[:-1]).encode()
    return files


# Implement only the production transport interface, with faults at externally observable mutation points.
class Memory:
    def __init__(self):
        self.rows = {}
        self.next_id = 1
        self.ref = None
        self.info = None
        self.verdict = True
        self.fault = None
        self.anonymous_fault = None

    def trip(self, operation, name):
        if self.fault == (operation, name):
            self.fault = None
            raise RuntimeError(f"injected {operation}: {name}")

    def release(self):
        return copy.deepcopy(self.info)

    def create(self, commit):
        self.ref = commit
        self.info = {"id": 1, "name": "Nightly", "body": publish.BODY, "prerelease": True}
        return self.release()

    def assets(self, release):
        return {value["name"]: {"id": key, "name": value["name"]} for key, value in self.rows.items()}

    def read(self, asset):
        return self.rows[asset["id"]]["data"]

    def anonymous(self, name):
        data = self.read(self.assets(self.info)[name])
        return b"damaged anonymous bytes" if name == self.anonymous_fault else data

    def upload(self, release, name, data):
        self.trip("upload", name)
        key = self.next_id
        self.next_id += 1
        self.rows[key] = {"name": name, "data": data}
        return {"id": key, "name": name}

    def delete(self, asset):
        self.trip("delete", asset["name"])
        del self.rows[asset["id"]]

    def rename(self, asset, name):
        self.trip("rename", name)
        self.rows[asset["id"]]["name"] = name
        return {"id": asset["id"], "name": name}

    def tag(self):
        return self.ref

    def set_tag(self, sha):
        self.trip("tag", sha)
        self.ref = sha

    def delete_release(self, release):
        self.info = None
        self.rows.clear()

    def metadata(self, release, value):
        self.trip("metadata", value["name"])
        self.info.update(value)

    def verified(self, run_id, run_attempt):
        return self.verdict

    def stable(self):
        return {name: self.read(asset) for name, asset in self.assets(self.info).items() if name in package.FILES}

    def transaction(self):
        return json.loads(self.read(self.assets(self.info)[publish.TRANSACTION]))


class TransactionTests(unittest.TestCase):
    def setUp(self):
        self.remote = Memory()
        self.old = candidate(10)
        self.assertTrue(publish.publish(self.remote, self.old, f"{10:040x}", 10))
        publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.remote.info["body"] = "original metadata"

    def deliver(self, run=20):
        return publish.publish(self.remote, candidate(run), f"{run:040x}", run)

    def assert_restored(self):
        self.assertEqual(self.remote.stable(), self.old)
        self.assertEqual(self.remote.ref, f"{10:040x}")
        self.assertEqual(self.remote.info["body"], "original metadata")
        self.assertNotIn(publish.TRANSACTION, self.remote.assets(self.remote.info))

    def test_complete_replacement_retains_backups_until_native_success(self):
        self.assertTrue(self.deliver())
        self.assertEqual(self.remote.stable(), candidate(20))
        assets = self.remote.assets(self.remote.info)
        for name, data in self.old.items():
            self.assertEqual(self.remote.read(assets[publish.BACKUP + name]), data)
        self.remote.verdict = None
        with self.assertRaisesRegex(RuntimeError, "still pending"):
            publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.remote.verdict = True
        publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.assertEqual(set(self.remote.assets(self.remote.info)), set(package.FILES))

    # Finalization removes only scratch assets and can safely replay after losing its response.
    def test_verified_cleanup_preserves_installed_assets(self):
        self.deliver()
        assets = self.remote.assets(self.remote.info)
        expected = {name: assets[name] for name in package.FILES}
        publish.finalize(self.remote, f"{20:040x}", 20, 1)
        publish.finalize(self.remote, f"{20:040x}", 20, 1)
        self.assertEqual(self.remote.assets(self.remote.info), expected)
        self.assertEqual(self.remote.stable(), candidate(20))
        self.assertEqual(self.remote.tag(), f"{20:040x}")

    # A delayed job must leave a replacement from another run or attempt intact.
    def test_stale_cleanup_leaves_current_marker_and_backups(self):
        self.deliver()
        before = copy.deepcopy(self.remote.rows)
        publish.finalize(self.remote, f"{20:040x}", 19, 1)
        publish.finalize(self.remote, f"{20:040x}", 20, 2)
        publish.finalize(self.remote, f"{19:040x}", 20, 1)
        self.assertEqual(self.remote.rows, before)

    # A failed check must leave rollback to the serialized recovery path.
    def test_uncertified_cleanup_preserves_rollback(self):
        self.deliver()
        before = copy.deepcopy(self.remote.rows)
        # Both incomplete and terminal negative results must retain all recovery data.
        for verdict in (None, False):
            self.remote.verdict = verdict
            with self.assertRaisesRegex(RuntimeError, "leave backups intact"):
                publish.finalize(self.remote, f"{20:040x}", 20, 1)
            self.assertEqual(self.remote.rows, before)
        publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.assert_restored()

    # Passing checks cannot authorize deletion after the public tag or payload changes.
    def test_cleanup_rechecks_published_identity(self):
        self.deliver()
        self.remote.ref = f"{30:040x}"
        with self.assertRaisesRegex(RuntimeError, "verification mismatch"):
            publish.finalize(self.remote, f"{20:040x}", 20, 1)
        self.remote.ref = f"{20:040x}"
        asset = self.remote.assets(self.remote.info)[package.ARCHIVES[0]]
        self.remote.rows[asset["id"]]["data"] = b"changed"
        with self.assertRaisesRegex(RuntimeError, "verification mismatch"):
            publish.finalize(self.remote, f"{20:040x}", 20, 1)
        publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.assert_restored()

    # Simulate interruption after deleting backups and before deleting the transaction marker.
    def test_next_publisher_resumes_verified_cleanup(self):
        self.deliver()
        self.remote.fault = ("delete", publish.TRANSACTION)
        with self.assertRaisesRegex(RuntimeError, "injected"):
            publish.finalize(self.remote, f"{20:040x}", 20, 1)
        self.assertEqual(self.remote.transaction()["run_id"], 20)
        self.assertTrue(self.deliver(30))
        self.assertEqual(self.remote.stable(), candidate(30))
        self.assertEqual(self.remote.transaction()["before"], {
            name: package.digest(data) for name, data in candidate(20).items()})

    def test_api_faults_restore_bytes_tag_and_metadata(self):
        for fault in (("rename", package.ARCHIVES[1]),
                      ("metadata", "Nightly"), ("rename", "SHA256SUMS")):
            with self.subTest(fault=fault):
                self.remote.fault = fault
                with self.assertRaisesRegex(RuntimeError, "injected"):
                    self.deliver()
                self.assert_restored()

    # A rejected publication ref must not even temporarily replace a stable download.
    def test_rejected_tag_preserves_stable_asset_ids(self):
        before = self.remote.assets(self.remote.info)
        self.remote.fault = ("tag", f"{20:040x}")
        with self.assertRaisesRegex(RuntimeError, "injected tag"):
            self.deliver()
        self.assert_restored()
        self.assertEqual(self.remote.assets(self.remote.info), before)

    # Reproduce the old writer dying after restoring payloads but before the checksum.
    def test_interrupted_rollback_repairs_manifest_even_if_ref_stays_blocked(self):
        self.deliver()
        transaction = self.remote.transaction()
        assets = self.remote.assets(self.remote.info)
        for name in package.FILES[:-1]:
            self.remote.delete(assets[name])
            self.remote.upload(self.remote.info, name, self.old[name])
        prior = self.remote.assets(self.remote.info)
        for attempt in range(2):
            self.remote.fault = ("tag", transaction["tag"])
            with self.assertRaisesRegex(RuntimeError, "injected tag"):
                self.deliver(21)
            self.assertEqual(self.remote.stable(), self.old)
            self.assertEqual(self.remote.transaction(), transaction)
            self.assertEqual(self.remote.tag(), transaction["commit"])
            current = self.remote.assets(self.remote.info)
            for name in package.FILES:
                self.assertEqual(self.remote.read(current[publish.BACKUP + name]), self.old[name])
                if attempt or name != "SHA256SUMS":
                    self.assertEqual(current[name], prior[name])
            prior = current
        publish.recover(self.remote, self.remote.release(), transaction)
        self.assert_restored()

    # Ref failures must explain the rejection without reproducing untrusted GitHub content.
    def test_ref_diagnostic_limits_api_evidence(self):
        remote = publish.GitHub("owner/repo", None)
        with patch.object(publish.subprocess, "run") as run:
            run.return_value.returncode = 1
            run.return_value.stdout = b'{"message":"private details without `workflows` permission"}'
            run.return_value.stderr = b"gh: private details (HTTP 403)"
            with self.assertRaises(RuntimeError) as failure:
                remote.api("git/refs/tags/nightly", "PATCH", {"sha": "private target"})
            self.assertEqual(str(failure.exception),
                "GitHub PATCH git/refs/tags/nightly: HTTP 403, without workflows permission")

    # Retrying a completed rollback must not require permission to write an unchanged ref.
    def test_matching_ref_is_read_only(self):
        remote = publish.GitHub("owner/repo", None)
        with patch.object(remote, "api", return_value={"object": {"sha": "same"}}) as api:
            remote.set_tag("same")
            api.assert_called_once_with("git/ref/tags/nightly", missing=True)

    def test_failed_anonymous_stable_download_restores_prior_set(self):
        self.remote.anonymous_fault = package.ARCHIVES[1]
        with self.assertRaisesRegex(ValueError, "anonymous stable"):
            self.deliver()
        self.assert_restored()

    def test_staging_failure_never_changes_stable_assets(self):
        self.remote.fault = ("upload", "_candidate-20-provenance.json")
        with self.assertRaisesRegex(RuntimeError, "injected"):
            self.deliver()
        self.assert_restored()
        self.assertTrue(self.deliver(21))
        self.assertFalse(any(name.startswith("_candidate-20-") for name in self.remote.assets(self.remote.info)))

    def test_failed_native_postcheck_restores_previous_verified_release(self):
        self.deliver()
        self.remote.verdict = False
        publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.assert_restored()

    def test_interrupted_replacement_is_recovered_before_another_transaction(self):
        original = self.remote.rename
        def interrupt(asset, name):
            if name == package.ARCHIVES[1]:
                raise SystemExit("runner cancelled")
            return original(asset, name)
        self.remote.rename = interrupt
        with self.assertRaises(SystemExit):
            self.deliver()
        self.remote.rename = original
        self.assertIn(publish.TRANSACTION, self.remote.assets(self.remote.info))
        publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.assert_restored()
        self.assertTrue(self.deliver(21))

    def test_interrupted_restore_cleanup_can_resume_without_deleted_backups(self):
        self.deliver()
        transaction = self.remote.transaction()
        self.remote.fault = ("delete", publish.BACKUP + package.ARCHIVES[1])
        with self.assertRaisesRegex(RuntimeError, "injected"):
            publish.restore(self.remote, self.remote.release(), transaction)
        self.assertEqual(self.remote.stable(), self.old)
        publish.recover(self.remote, self.remote.release(), transaction)
        self.assert_restored()

    def test_older_run_cannot_recover_or_overwrite_newer_publication(self):
        self.deliver(30)
        before = copy.deepcopy(self.remote.rows)
        self.assertFalse(self.deliver(20))
        self.assertEqual(self.remote.rows, before)
        publish.recover(self.remote, self.remote.release(), self.remote.transaction())
        self.assertFalse(self.deliver(20))
        self.assertEqual(self.remote.stable(), candidate(30))

    def test_same_run_can_retry_pending_native_verification_without_writes(self):
        self.deliver()
        before = copy.deepcopy(self.remote.rows)
        self.assertTrue(self.deliver())
        self.assertEqual(self.remote.rows, before)

    def test_incomplete_or_wrong_origin_input_never_mutates_remote(self):
        before = copy.deepcopy(self.remote.rows)
        for key in ("provenance.json", package.ARCHIVES[0]):
            files = candidate(20)
            files[key] += b"changed"
            with self.assertRaises(ValueError):
                publish.publish(self.remote, files, f"{20:040x}", 20)
        with self.assertRaises(ValueError):
            publish.publish(self.remote, candidate(20), f"{21:040x}", 20)
        self.assertEqual(self.remote.rows, before)

    def test_first_replacement_failure_restores_no_release_or_tag(self):
        remote = Memory()
        remote.fault = ("rename", package.ARCHIVES[1])
        with self.assertRaisesRegex(RuntimeError, "injected"):
            publish.publish(remote, candidate(20), f"{20:040x}", 20)
        self.assertIsNone(remote.release())
        self.assertIsNone(remote.tag())
        self.assertEqual(remote.rows, {})

    def test_first_staging_failure_restores_absence(self):
        remote = Memory()
        remote.fault = ("upload", "_candidate-20-provenance.json")
        with self.assertRaisesRegex(RuntimeError, "injected"):
            publish.publish(remote, candidate(20), f"{20:040x}", 20)
        self.assertIsNone(remote.release())
        self.assertIsNone(remote.tag())

    def test_interrupted_first_transaction_can_be_recovered_by_next_publisher(self):
        remote = Memory()
        original = remote.rename
        def interrupt(asset, name):
            if name == package.ARCHIVES[1]:
                raise SystemExit("runner cancelled")
            return original(asset, name)
        remote.rename = interrupt
        with self.assertRaises(SystemExit):
            publish.publish(remote, candidate(20), f"{20:040x}", 20)
        remote.rename = original
        self.assertTrue(publish.publish(remote, candidate(21), f"{21:040x}", 21))
        self.assertEqual(remote.stable(), candidate(21))

    def test_older_attempt_cannot_accept_or_restore_newer_attempt(self):
        files = candidate(20, 2)
        self.assertTrue(publish.publish(self.remote, files, f"{20:040x}", 20))
        before = copy.deepcopy(self.remote.rows)
        self.assertFalse(publish.publish(self.remote, candidate(20, 1), f"{20:040x}", 20))
        self.assertEqual(self.remote.rows, before)

    def test_native_results_are_bound_to_actual_workflow_attempt(self):
        remote = publish.GitHub("wove-lang/wove", Path("unused"))
        rows = [{"name": f"Nightly / Verify / {platform}", "conclusion": "success"}
                for platform in package.PLATFORMS]
        def api(path):
            if path.endswith("/jobs?per_page=100&page=1"):
                current = copy.deepcopy(rows)
                if "/attempts/2/" in path:
                    current[-1]["conclusion"] = "failure"
                return {"jobs": current}
            return {"status": "completed"}
        remote.api = api
        self.assertTrue(remote.verified(20, 1))
        self.assertFalse(remote.verified(20, 2))

    def test_partial_download_fails_closed(self):
        files = candidate(20)
        files[package.ARCHIVES[0]] = self.old[package.ARCHIVES[0]]
        with self.assertRaisesRegex(ValueError, "checksum mismatch"):
            package.verify_set(files)
        files = candidate(20)
        files["SHA256SUMS"] = self.old["SHA256SUMS"]
        with self.assertRaisesRegex(ValueError, "checksum mismatch"):
            package.verify_set(files)


if __name__ == "__main__":
    unittest.main()
