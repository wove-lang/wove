# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Package existing CI outputs and verify an installed nightly without repository inputs."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile
import urllib.request
import zipfile

PLATFORMS = ("linux-x86_64", "linux-arm64", "macos-arm64")
ARCHIVES = tuple(f"wovec-{platform}.tar.gz" for platform in PLATFORMS)
PAYLOADS = (*ARCHIVES, "wove-language.vsix")
FILES = (*PAYLOADS, "provenance.json", "SHA256SUMS")
MEMBERS = ("wovec", "LICENSE-MIT", "LICENSE-APACHE")


# Hash exact downloaded or packaged bytes, independent of filesystem timestamps.
def digest(data):
    return hashlib.sha256(data).hexdigest()


# Keep provenance serialization identical in packaging, publication and recovery.
def json_bytes(value):
    return (json.dumps(value, indent=2, sort_keys=True) + "\n").encode()


# Require the complete checksum/provenance domain before trusting any installed member.
def verify_set(files):
    lines = files["SHA256SUMS"].decode("ascii").splitlines()
    hashes = {}
    # Read one checksum per fixed public filename, rejecting duplicates.
    for line in lines:
        checksum, name = line.split("  ")
        # No arbitrary filename or repeated row can enter the trusted checksum set.
        if name in hashes or name not in FILES[:-1] or len(checksum) != 64:
            raise ValueError("unexpected or duplicate checksum entry")
        int(checksum, 16)
        hashes[name] = checksum
    # A partial manifest cannot certify a nightly set.
    if set(hashes) != set(FILES[:-1]):
        raise ValueError("incomplete nightly checksum set")
    # Verify every downloaded member before using its provenance or executable.
    for name, data in files.items():
        # Even valid provenance is unusable if its downloaded bytes fail the checksum.
        if name != "SHA256SUMS" and digest(data) != hashes[name]:
            raise ValueError(f"nightly checksum mismatch: {name}")
    facts = json.loads(files["provenance.json"])
    # The origin record and checksum commit point must describe identical payloads.
    if facts["sha256"] != {name: hashes[name] for name in PAYLOADS}:
        raise ValueError("checksum/provenance disagreement")
    # Retain the full source identity rather than a short version suffix.
    if len(facts["commit"]) != 40 or int(facts["commit"], 16) < 0:
        raise ValueError("invalid originating commit")
    # Require all platform versions and a real originating workflow run.
    if set(facts["versions"]) != set(ARCHIVES) or facts["run_id"] <= 0 or facts["run_attempt"] <= 0:
        raise ValueError("incomplete compiler provenance")
    return facts


# Only the fixed executable and license files belong in the relocatable archive.
def extract(archive, directory):
    # Inspect tar metadata before writing any member into the clean directory.
    with tarfile.open(archive, "r:gz") as source:
        members = source.getmembers()
        # Reject extra, missing or duplicate archive entries before extraction.
        if sorted(member.name for member in members) != sorted(MEMBERS):
            raise ValueError("unexpected compiler archive membership")
        # Extract only the fixed regular files with their declared installed modes.
        for member in members:
            # Symlinks and incorrect executable permissions cannot become installed products.
            if not member.isfile() or member.mode != (0o755 if member.name == "wovec" else 0o644):
                raise ValueError("invalid archive file type or mode")
            (directory / member.name).write_bytes(source.extractfile(member).read())
            (directory / member.name).chmod(member.mode)
    return directory / "wovec"


# Run the unpacked executable and Clang from a fresh project with no source-tree dependency.
def smoke(archive, version, fixture, scratch):
    # The installed compiler must work without the repository configuration or imports.
    with tempfile.TemporaryDirectory(prefix="nightly-", dir=scratch) as temporary:
        root = Path(temporary)
        compiler = extract(archive, root)
        result = subprocess.check_output([compiler, "--version"], cwd=root, text=True).strip()
        # Version reporting must survive relocation and match the packaged origin.
        if result != version:
            raise ValueError(f"compiler version mismatch: {result!r} != {version!r}")
        shutil.copyfile(fixture, root / "main.wove")
        subprocess.run([compiler, "check", "main.wove"], cwd=root, check=True)
        subprocess.run([compiler, "build", "--jobs", "1", "main.wove", "-o", "smoke"], cwd=root, check=True)
        result = subprocess.run([root / "smoke"], cwd=root, check=False)
        # The native executable must exercise the declared Clang-backed result.
        if result.returncode != 42:
            raise ValueError(f"installed compiler smoke returned {result.returncode}")


# Package the existing final compiler, preserving executable mode inside tar rather than artifact ZIP.
def compiler_package(args):
    name = f"wovec-{args.platform}.tar.gz"
    version = subprocess.check_output([args.compiler.resolve(), "--version"], text=True).strip()
    metadata = args.version_file.read_text().strip()
    # Bind the executable to its original build metadata and this scheduled checkout.
    if not version.startswith("wovec ") or not version.endswith("." + metadata) or not metadata.endswith("-" + args.commit[:7]):
        raise ValueError("existing final compiler and original version asset disagree")
    archive = args.output / name
    # Tar carries the executable bit through Actions artifact ZIP transport.
    with tarfile.open(archive, "w:gz") as output:
        # Include the existing binary bytes and both redistribution licenses.
        for name_in_tar, source in zip(MEMBERS, (args.compiler, Path("LICENSE-MIT"), Path("LICENSE-APACHE"))):
            member = output.gettarinfo(str(source), arcname=name_in_tar)
            member.mode = 0o755 if name_in_tar == "wovec" else 0o644
            member.uid = member.gid = 0
            member.uname = member.gname = ""
            # Copy bytes directly without interpreting the compiler executable.
            with source.open("rb") as data:
                output.addfile(member, data)
    smoke(archive, version, args.fixture, args.scratch)
    record(args, archive, version)


# Preserve the existing VSIX bytes; require its standard package entry and intact ZIP members.
def vscode_package(args):
    # Use the existing extension package, rejecting corrupt ZIP content.
    with zipfile.ZipFile(args.vsix) as package:
        # A damaged extension must fail the matrix before publication.
        if package.testzip() is not None:
            raise ValueError("corrupt VSIX")
        json.loads(package.read("extension/package.json"))
    target = args.output / "wove-language.vsix"
    shutil.copyfile(args.vsix, target)
    record(args, target, None)


# Bind each matrix output to the same exact checkout commit before gathering it in the publisher.
def record(args, asset, version):
    (args.output / (asset.name + ".json")).write_bytes(json_bytes({
        "commit": args.commit, "sha256": digest(asset.read_bytes()), "version": version,
    }))


# Gather all four successful matrix outputs into one immutable, fully verified local publication set.
def assemble(directory, output, commit, run_id, run_attempt=1):
    output.mkdir(parents=True, exist_ok=True)
    versions = {}
    hashes = {}
    # Every required matrix output must belong to this exact scheduled commit.
    for name in PAYLOADS:
        data = (directory / name).read_bytes()
        facts = json.loads((directory / (name + ".json")).read_bytes())
        # Reject a mismatched producer or a changed artifact before staging releases.
        if facts["commit"] != commit or digest(data) != facts["sha256"]:
            raise ValueError(f"matrix artifact provenance mismatch: {name}")
        hashes[name] = digest(data)
        # VSIX has its own package version; compiler versions remain platform-specific facts.
        if name in ARCHIVES:
            versions[name] = facts["version"]
        (output / name).write_bytes(data)
    # All native builds must report the same source version.
    if len(set(versions.values())) != 1:
        raise ValueError("matrix compiler versions disagree")
    provenance = {"commit": commit, "run_id": run_id, "run_attempt": run_attempt, "versions": versions, "sha256": hashes}
    (output / "provenance.json").write_bytes(json_bytes(provenance))
    hashes["provenance.json"] = digest((output / "provenance.json").read_bytes())
    (output / "SHA256SUMS").write_text("".join(f"{hashes[name]}  {name}\n" for name in FILES[:-1]))
    verify_set({name: (output / name).read_bytes() for name in FILES})


# Download without credentials, bind the expected run/commit, and reject a partial or changing release.
def anonymous(args):
    base = f"https://github.com/{args.repository}/releases/download/nightly/"
    # urllib receives no GitHub token, cookies or authenticated CLI configuration.
    def download(name):
        # Use a fresh unauthenticated HTTPS request for each public asset.
        with urllib.request.urlopen(base + name, timeout=120) as response:
            return response.read()
    archive = f"wovec-{args.platform}.tar.gz"
    files = {name: download(name) for name in ("SHA256SUMS", "provenance.json", archive)}
    facts = verify_set(files)
    # A different publication cannot silently satisfy this run's verification.
    if facts["commit"] != args.commit or facts["run_id"] != args.run_id or facts["run_attempt"] != args.run_attempt:
        raise ValueError("nightly is not this scheduled publication")
    # A concurrent replacement requires retrying the complete download.
    if download("SHA256SUMS") != files["SHA256SUMS"]:
        raise ValueError("nightly changed during download; retry the complete set")
    # Keep downloaded products out of the source tree during native verification.
    with tempfile.TemporaryDirectory(prefix="nightly-download-", dir=args.scratch) as temporary:
        path = Path(temporary) / archive
        path.write_bytes(files[archive])
        smoke(path, facts["versions"][archive], args.fixture, args.scratch)


# Expose only the packaging and public verification operations used by this workflow.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    # Share CLI arguments only where the corresponding operation uses them.
    for command in ("compiler", "vscode", "anonymous"):
        action = sub.add_parser(command)
        action.add_argument("--commit", required=True)
        # Only packaging commands publish run artifacts.
        if command != "anonymous":
            action.add_argument("--output", type=Path, required=True)
        # Only native commands extract and execute a compiler.
        if command != "vscode":
            action.add_argument("--platform", choices=PLATFORMS, required=True)
            action.add_argument("--fixture", type=Path, required=True)
            action.add_argument("--scratch", type=Path, required=True)
        # Compiler packaging uses the existing final product and its original version file.
        if command == "compiler":
            action.add_argument("--compiler", type=Path, required=True)
            action.add_argument("--version-file", type=Path, required=True)
        # VSIX packaging consumes the existing build output unchanged.
        if command == "vscode":
            action.add_argument("--vsix", type=Path, required=True)
        # Public verification is bound to the scheduled publisher's run and repository.
        if command == "anonymous":
            action.add_argument("--repository", required=True)
            action.add_argument("--run-id", type=int, required=True)
            action.add_argument("--run-attempt", type=int, required=True)
    args = parser.parse_args()
    # Anonymous verification uses disposable scratch, never an output artifact directory.
    if args.command != "anonymous":
        args.output.mkdir(parents=True, exist_ok=True)
    {"compiler": compiler_package, "vscode": vscode_package, "anonymous": anonymous}[args.command](args)


# Run packaging only through its explicit CLI entry point.
if __name__ == "__main__":
    main()
