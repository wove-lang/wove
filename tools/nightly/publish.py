# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""One serialized writer for the fixed nightly prerelease; never an atomic asset transaction."""

import argparse
import json
import os
import re
from pathlib import Path
import subprocess
import urllib.parse
import urllib.request

from package import FILES, PLATFORMS, assemble, digest, json_bytes, verify_set

TRANSACTION = "_nightly-transaction.json"
BACKUP = "_recovery-"
BODY = """Rolling nightly compiler build. This prerelease is updated in place.

Download SHA256SUMS, provenance.json and your platform archive. Verify both files
against SHA256SUMS, then fetch SHA256SUMS again and require identical bytes.
provenance.json identifies the exact source commit, workflow run and compiler
versions. Do not infer provenance from the moving tag or an individual asset.
GitHub replaces assets individually: a partial/changing set must be rejected and
retried in full. Underscore-prefixed assets are recovery/staging data, not installs.

See docs/nightly.md in the repository for the verification and recovery contract.
"""


# Isolate GitHub operations so transaction failures can be exercised without touching releases or tags.
class GitHub:
    # Bind this writer to the workflow repository and private runner scratch.
    def __init__(self, repository, scratch):
        self.repository = repository
        self.scratch = scratch
        self.prefix = f"repos/{repository}/"

    # Keep request payloads out of shell quoting and pass the existing Actions token only through gh.
    def api(self, path, method="GET", value=None, missing=False):
        command = ["gh", "api", self.prefix + path, "--method", method]
        # Serialize JSON on stdin instead of constructing shell or query expressions.
        if value is not None:
            command += ["--input", "-"]
        result = subprocess.run(command, input=json_bytes(value) if value is not None else None, capture_output=True)
        # Report only fixed categories and numeric status, never raw API output or request data.
        if result.returncode:
            status = re.search(rb"\bHTTP (\d{3})\b", result.stderr)
            # Only expected missing-resource responses become absence.
            if missing and status and status[1] == b"404":
                return None
            evidence = (result.stdout + result.stderr).lower().replace(b"`", b"")
            reason = "request failed"
            # Distinguish common ref rejection causes without echoing server-controlled messages.
            for phrase in (b"without workflows permission", b"resource not accessible by integration",
                           b"repository rule violations", b"protected tag", b"rate limit exceeded"):
                # Use the known literal only, even when the response includes private context.
                if phrase in evidence:
                    reason = phrase.decode()
                    break
            code = f"HTTP {status[1].decode()}" if status else f"gh exit {result.returncode}"
            raise RuntimeError(f"GitHub {method} {path.split('?')[0]}: {code}, {reason}")
        return json.loads(result.stdout) if result.stdout else None

    # Release and tag discovery is read-only until the full local candidate has passed verification.
    def release(self):
        return self.api("releases/tags/nightly", missing=True)

    # Follow all asset pages so interrupted staging cannot hide a stable or recovery member.
    def assets(self, release):
        rows = []
        page = 1
        # Release staging may span multiple asset pages after an interruption.
        while True:
            batch = self.api(f"releases/{release['id']}/assets?per_page=100&page={page}")
            rows.extend(batch)
            # A short page establishes complete release-asset discovery.
            if len(batch) < 100:
                return {row["name"]: row for row in rows}
            page += 1

    # Retrieve exact asset bytes by immutable asset ID rather than a cached stable URL.
    def read(self, asset):
        return subprocess.check_output(["gh", "api", self.prefix + f"releases/assets/{asset['id']}",
                                        "--header", "Accept: application/octet-stream"])

    # Anonymous public reads deliberately bypass gh, tokens and authenticated artifact URLs.
    def anonymous(self, name):
        url = f"https://github.com/{self.repository}/releases/download/nightly/{urllib.parse.quote(name)}"
        # Public verification must not reuse the authenticated API transport.
        with urllib.request.urlopen(url, timeout=120) as response:
            return response.read()

    # Upload only controlled basenames into the one fixed prerelease.
    def upload(self, release, name, data):
        path = self.scratch / name
        path.write_bytes(data)
        url = release["upload_url"].split("{", 1)[0] + "?name=" + urllib.parse.quote(name)
        return json.loads(subprocess.check_output(["gh", "api", url, "--method", "POST", "--header",
                                                   "Content-Type: application/octet-stream", "--input", str(path)]))

    # Individual deletion is never used until complete verified backup bytes are remotely retained.
    def delete(self, asset):
        self.api(f"releases/assets/{asset['id']}", "DELETE")

    # Renaming a staged asset avoids uploading new stable bytes inside the replacement window.
    def rename(self, asset, name):
        return self.api(f"releases/assets/{asset['id']}", "PATCH", {"name": name})

    # Preserve the actual ref object when restoring even a previously annotated nightly tag.
    def tag(self):
        value = self.api("git/ref/tags/nightly", missing=True)
        return value["object"]["sha"] if value else None

    # Only the fixed nightly ref may move; ordinary releases are outside this writer.
    def set_tag(self, sha):
        current = self.tag()
        # An unchanged ref needs no write, including after a rejected publication.
        if current == sha:
            return
        # Rollback restores the exact former ref, including its absence.
        if sha is None:
            self.api("git/refs/tags/nightly", "DELETE")
        # Create a missing nightly ref without affecting other tags.
        elif current is None:
            self.api("git/refs", "POST", {"ref": "refs/tags/nightly", "sha": sha})
        else:
            self.api("git/refs/tags/nightly", "PATCH", {"sha": sha, "force": True})

    # A first installation creates only the rolling prerelease and does not change the latest stable release.
    def create(self, commit):
        return self.api("releases", "POST", {"tag_name": "nightly", "target_commitish": commit,
            "name": "Nightly", "body": BODY, "prerelease": True, "make_latest": "false"})

    # An initial failed transaction restores absence, without leaving an empty release behind.
    def delete_release(self, release):
        self.api(f"releases/{release['id']}", "DELETE")

    # Release metadata participates in rollback along with assets and the tag.
    def metadata(self, release, value):
        self.api(f"releases/{release['id']}", "PATCH", {**value, "make_latest": "false"})

    # Pending post-publication checks are not success; any failed or missing terminal check requires recovery.
    def verified(self, run_id, run_attempt):
        jobs = []
        page = 1
        # Read the complete native job result set rather than one paginated subset.
        while True:
            batch = self.api(f"actions/runs/{run_id}/attempts/{run_attempt}/jobs?per_page=100&page={page}")["jobs"]
            jobs.extend(batch)
            # A short job page establishes complete workflow-job discovery.
            if len(batch) < 100:
                break
            page += 1
        run = self.api(f"actions/runs/{run_id}/attempts/{run_attempt}")
        names = {f"Nightly / Verify / {platform}" for platform in PLATFORMS}
        selected = {row["name"]: row for row in jobs if row["name"] in names}
        # Every supported platform must actually complete successfully.
        if set(selected) == names and all(row["conclusion"] == "success" for row in selected.values()):
            return True
        # Missing terminal, cancelled and failed native checks do not certify publication.
        if run["status"] == "completed" or any(row["conclusion"] not in (None, "success") for row in selected.values()):
            return False
        return None


# Compare downloaded bytes as well as API metadata before treating a remote asset as recoverable.
def checked_upload(remote, release, name, data):
    previous = remote.assets(release).get(name)
    # Replacing private staging data never removes a stable install asset.
    if previous:
        remote.delete(previous)
    asset = remote.upload(release, name, data)
    # An upload is not a recoverable copy until its bytes have been read back.
    if asset["name"] != name or remote.read(asset) != data:
        raise ValueError(f"uploaded asset mismatch: {name}")
    return asset


# Remove transaction-specific scratch only after a coherent restore or successful native verification.
def cleanup(remote, release, transaction):
    prefix = f"_candidate-{transaction['run_id']}-"
    # Remove only the completed transaction's candidates and reserved recovery copies.
    for name, asset in remote.assets(release).items():
        # Keep every stable filename untouched during scratch cleanup.
        if name.startswith(prefix) or name.startswith(BACKUP):
            remote.delete(asset)
    # The marker is last: an interrupted cleanup remains safe to retry.
    marker = remote.assets(release).get(TRANSACTION)
    # Absence after an interrupted final cleanup is harmless.
    if marker:
        remote.delete(marker)


# Retain the marker and backups until both the prior ref and release state are restored.
def finish_restore(remote, release, transaction):
    remote.set_tag(transaction["tag"])
    # Do not retire recovery data on an unconfirmed ref update.
    if remote.tag() != transaction["tag"]:
        raise RuntimeError("nightly tag restoration not confirmed")
    # Initial failure restores the absence of a public release.
    if transaction["created"]:
        remote.delete_release(release)
    else:
        remote.metadata(release, transaction["metadata"])
        cleanup(remote, release, transaction)


# Restore all prior bytes, checksum marker last, while retaining backups if any recovery operation fails.
def restore(remote, release, transaction):
    assets = remote.assets(release)
    before = transaction["before"]
    saved = {}
    # Validate every remote backup before modifying the partially published stable set.
    for name, checksum in before.items():
        data = remote.read(assets[BACKUP + name])
        # Damaged recovery bytes must stop recovery without destroying remaining backups.
        if digest(data) != checksum:
            raise ValueError(f"damaged recovery asset: {name}")
        saved[name] = data
    # A previous working set must still have coherent checksum and provenance records.
    if saved:
        verify_set(saved)
    # Repair even an interrupted older rollback with only the checksum left to restore.
    for name in FILES:
        current = assets.get(name)
        # Keep already restored assets available and preserve their immutable IDs.
        if current and remote.read(current) == saved.get(name):
            continue
        # Clear a mismatched stable name before restoring its verified backup.
        if current:
            remote.delete(current)
        # An initially absent nightly has no old payload to install.
        if name in saved:
            checked_upload(remote, release, name, saved[name])
    # A rejected ref write must leave a coherent prior set, including its checksum manifest.
    if saved:
        restored = remote.assets(release)
        verify_set({name: remote.read(restored[name]) for name in FILES})
    finish_restore(remote, release, transaction)


# Require the exact published bytes, tag and native job results on both cleanup paths.
def verified_candidate(remote, transaction, hashes):
    complete = hashes == transaction["after"] and remote.tag() == transaction["commit"]
    verdict = remote.verified(transaction["run_id"], transaction["run_attempt"]) if complete else False
    # Pending native checks cannot promote a transaction or authorize backup removal.
    if verdict is None:
        raise RuntimeError("nightly native verification is still pending; leave backups intact")
    return verdict


# A delayed cleanup job has no authority over a different publication or a restored release.
def finalize(remote, commit, run_id, run_attempt):
    release = remote.release()
    # Never touch a missing release or one promoted to a stable release.
    if not release or not release["prerelease"]:
        return
    assets = remote.assets(release)
    # An earlier cleanup may already have succeeded.
    if TRANSACTION not in assets:
        return
    transaction = json.loads(remote.read(assets[TRANSACTION]))
    # A new writer may have retired this marker and published another candidate first.
    if (transaction["run_id"], transaction["run_attempt"], transaction["commit"]) != (run_id, run_attempt, commit):
        return
    hashes = {name: digest(remote.read(assets[name])) for name in FILES}
    # Leave any damaged or uncertified set to the existing recovery path.
    if not verified_candidate(remote, transaction, hashes):
        raise RuntimeError("nightly verification mismatch; leave backups intact")
    cleanup(remote, release, transaction)


# A surviving marker represents a pending transaction, never a last-known-good nightly by itself.
def recover(remote, release, transaction):
    assets = remote.assets(release)
    # Recovery may have completed before interruption during scratch cleanup.
    current = {name: remote.read(assets[name]) for name in FILES if name in assets}
    hashes = {name: digest(data) for name, data in current.items()}
    # Cleanup can resume after restoration without depending on already deleted backups.
    if hashes == transaction["before"]:
        # Validate the prior set even when only ref or cleanup work remains.
        if current:
            verify_set(current)
        finish_restore(remote, release, transaction)
        return
    # Only successful native verification retires the previous recoverable set.
    if verified_candidate(remote, transaction, hashes):
        cleanup(remote, release, transaction)
    else:
        restore(remote, release, transaction)


# Publish only a complete preverified set; SHA256SUMS is the final checksum/provenance commit point.
def publish(remote, files, commit, run_id):
    facts = verify_set(files)
    # Reject a mixed source/run identity before any release operation.
    if facts["commit"] != commit or facts["run_id"] != run_id or set(files) != set(FILES):
        raise ValueError("publication input identity mismatch")
    incoming = (run_id, facts["run_attempt"])
    release = remote.release()
    created = release is None
    # Never repurpose an existing stable release as the nightly prerelease.
    if release and not release["prerelease"]:
        raise ValueError("nightly exists but is not a prerelease")
    # Resolve all prior publication state before attempting another replacement.
    if release:
        assets = remote.assets(release)
        marker = assets.get(TRANSACTION)
        # A remote marker carries interruption and post-verification authority across runners.
        if marker:
            transaction = json.loads(remote.read(marker))
            # An older queued run may neither replace nor roll back a newer transaction.
            if (transaction["run_id"], transaction["run_attempt"]) > incoming:
                return False
            # A rerun of an already committed candidate can repeat its read-only native checks.
            if (transaction["run_id"], transaction["run_attempt"]) == incoming and transaction["after"] == {name: digest(data) for name, data in files.items()}:
                current = remote.assets(release)
                # A byte-identical committed rerun may repeat checks without republishing.
                if remote.tag() == commit and all(name in current and remote.read(current[name]) == data for name, data in files.items()):
                    return True
            recover(remote, release, transaction)
            release = remote.release()
            created = release is None
        assets = remote.assets(release) if release else {}
        # A previously committed newer run wins over an older queued publisher.
        if "provenance.json" in assets:
            existing = verify_set({name: remote.read(assets[name]) for name in FILES})
            # Run IDs prevent stale publication even after backups have been retired.
            if (existing["run_id"], existing["run_attempt"]) >= incoming:
                return False
    old_tag = remote.tag()
    # The first complete candidate creates only the fixed nightly prerelease.
    if release is None:
        release = remote.create(commit)
    assets = remote.assets(release)
    previous = {name: remote.read(assets[name]) for name in FILES if name in assets}
    # Existing stable assets require a complete coherent prior set.
    if previous:
        # Unknown unmarked partial state needs explicit repair rather than guessed provenance.
        if set(previous) != set(FILES):
            raise ValueError("unmarked incomplete nightly; preserve it for explicit repair")
        verify_set(previous)
    transaction = {"created": created, "run_id": run_id, "run_attempt": facts["run_attempt"], "commit": commit, "tag": old_tag,
        "metadata": {key: release[key] for key in ("name", "body", "prerelease")},
        "before": {name: digest(data) for name, data in previous.items()},
        "after": {name: digest(data) for name, data in files.items()}}
    # An interruption before the marker cannot have changed stable bytes; discard only private leftovers.
    for name, asset in remote.assets(release).items():
        # These reserved names cannot be consumer install inputs.
        if name.startswith("_candidate-") or name.startswith(BACKUP):
            remote.delete(asset)
    # A staging exception must not leave a newly created release as an apparent prior nightly.
    try:
        # All backups and candidates are verified before publishing the durable recovery marker.
        for name, data in previous.items():
            checked_upload(remote, release, BACKUP + name, data)
        staged = {}
        # Stage and independently download every candidate before touching stable names.
        for name, data in files.items():
            staged[name] = checked_upload(remote, release, f"_candidate-{run_id}-{name}", data)
            # Staged API success alone does not establish anonymous availability.
            if remote.anonymous(staged[name]["name"]) != data:
                raise ValueError(f"anonymous staged download mismatch: {name}")
        checked_upload(remote, release, TRANSACTION, json_bytes(transaction))
    except Exception:
        # Before the first marker, only first-release creation changed the prior public state.
        if created:
            restore(remote, release, transaction)
        raise
    # After the marker exists, every ordinary publication failure restores the prior state.
    try:
        # Reject a forbidden tag move before disturbing any stable asset.
        remote.set_tag(commit)
        # Confirm the target before replacing the previous verified downloads.
        if remote.tag() != commit:
            raise RuntimeError("nightly tag update not confirmed")
        # Replace each stable payload and provenance while the previous checksum marker remains.
        for name in FILES[:-1]:
            current = remote.assets(release).get(name)
            # Only verified remote backups authorize removing an existing stable asset.
            if current:
                remote.delete(current)
            remote.rename(staged[name], name)
            # Fail and recover if the public stable URL serves unexpected bytes.
            if remote.anonymous(name) != files[name]:
                raise ValueError(f"anonymous stable download mismatch: {name}")
        remote.metadata(release, {"name": "Nightly", "body": BODY, "prerelease": True})
        current = remote.assets(release).get("SHA256SUMS")
        # Publish the new checksum marker only after payloads, tag and metadata succeeded.
        if current:
            remote.delete(current)
        remote.rename(staged["SHA256SUMS"], "SHA256SUMS")
        public = {name: remote.anonymous(name) for name in FILES}
        verify_set(public)
        # The anonymous completed set must be the exact locally verified candidate.
        if public != files:
            raise ValueError("anonymous final nightly identity mismatch")
    except Exception:
        restore(remote, release, transaction)
        raise
    # Keep backups and marker until all three read-only native verification jobs have succeeded.
    return True


# The scheduled workflow is the only production caller; local tests inject a fake remote.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repository", required=True)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--input", type=Path)
    mode.add_argument("--finalize", action="store_true")
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--run-id", type=int, required=True)
    parser.add_argument("--run-attempt", type=int, required=True)
    args = parser.parse_args()
    args.scratch.mkdir(parents=True, exist_ok=True)
    remote = GitHub(args.repository, args.scratch)
    # Cleanup runs on a separate runner without the build artifacts.
    if args.finalize:
        finalize(remote, args.commit, args.run_id, args.run_attempt)
        return
    assembled = args.scratch / "assembled"
    assemble(args.input, assembled, args.commit, args.run_id, args.run_attempt)
    files = {name: (assembled / name).read_bytes() for name in FILES}
    changed = publish(remote, files, args.commit, args.run_id)
    # Read-only native jobs run only for a newly committed or explicitly resumed candidate.
    with open(os.environ["GITHUB_OUTPUT"], "a") as output:
        output.write(f"attempt={args.run_attempt}\n")
        output.write(f"published={'true' if changed else 'false'}\n")


# Only the scheduled CLI entry point obtains a real GitHub transport.
if __name__ == "__main__":
    main()
