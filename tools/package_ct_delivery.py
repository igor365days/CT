#!/usr/bin/env python3
"""Create and verify the standard standalone CT delivery package."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import struct
import zipfile
from datetime import datetime, timezone
from pathlib import Path

TARGETS = {
    "esp32c3": {
        "board": "ESP32-C3",
        "fqbn": "esp32:esp32:esp32c3:PartitionScheme=min_spiffs",
        "chip_id": 5,
        "artifact_prefix": "ct-firmware-esp32c3-",
    },
    "classic-esp32": {
        "board": "ESP32",
        "fqbn": "esp32:esp32:esp32:PartitionScheme=min_spiffs",
        "chip_id": 0,
        "artifact_prefix": "ct-firmware-classic-esp32-",
    },
}
EXCLUDED_DIRS = {
    ".git", ".venv", "__pycache__", ".pytest_cache", ".mypy_cache",
    "node_modules", "build", "build-src", "dist", ".pio",
}
EXCLUDED_FILES = {".github/workflows/scaleprinter-integration.yml"}


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def read_ct_version(repo: Path) -> str:
    sketch = repo / "projects/ct_transition_v0_1/ct_transition_v0_1.ino"
    match = re.search(
        r'FIRMWARE_VERSION\s*=\s*"([^"]+)"',
        sketch.read_text(encoding="utf-8"),
    )
    if not match:
        raise SystemExit(f"CT FIRMWARE_VERSION source not found: {sketch}")
    version = match.group(1)
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        raise SystemExit(f"CT source version must be SemVer MAJOR.MINOR.PATCH, got {version!r}")
    return version


def validate_version_identity(build_type: str, version: str, ref: str, source_version: str) -> None:
    if build_type == "stable":
        if version != source_version or ref != "v" + source_version:
            raise SystemExit("stable tag, package version and CT source version do not match")
    elif build_type == "stable-dry-run":
        valid_ref = ref.startswith("refs/heads/") or (
            ref.startswith("refs/pull/") and ref.endswith("/merge")
        )
        if version != source_version or not valid_ref:
            raise SystemExit("stable dry-run must use the canonical CT version from a branch or PR merge ref")
    elif version != source_version + "-dev":
        raise SystemExit("development package version must be the source version plus -dev")


def set_staged_version(sketch: Path, source_version: str, build_version: str) -> None:
    text = sketch.read_text(encoding="utf-8")
    pattern = re.compile(r'(const\s+char\s*\*\s*FIRMWARE_VERSION\s*=\s*)"([^"]+)"\s*;')
    match = pattern.search(text)
    if not match or match.group(2) != source_version:
        raise SystemExit("staged CT sketch does not match the canonical source version")
    updated = pattern.sub(
        lambda item: item.group(1) + '"' + build_version + '";',
        text,
        count=1,
    )
    sketch.write_text(updated, encoding="utf-8")


def verify_ota_image(path: Path, expected_chip_id: int) -> None:
    if not path.is_file() or path.stat().st_size < 24:
        raise SystemExit(f"missing or empty firmware image: {path}")
    with path.open("rb") as stream:
        header = stream.read(24)
    if header[0] != 0xE9:
        raise SystemExit(f"{path.name}: not an ESP application image (invalid image magic)")
    if header[1] == 0:
        raise SystemExit(f"{path.name}: ESP image has no segments")
    chip_id = struct.unpack_from("<H", header, 12)[0]
    if chip_id != expected_chip_id:
        raise SystemExit(
            f"{path.name}: chip ID mismatch; expected {expected_chip_id}, got {chip_id}"
        )


def verify_ota_writer_contract(repo: Path) -> None:
    source = (repo / "projects/ct_transition_v0_1/ct_transition_v0_1.ino").read_text(encoding="utf-8")
    normalized = " ".join(source.split())
    if "Update.begin(updateSize, U_FLASH)" not in normalized:
        raise SystemExit("CT OTA writer does not use the application flash partition (U_FLASH)")
    if "Update.end(true)" not in normalized:
        raise SystemExit("CT OTA writer finalization contract was not found")


def find_target_artifact(root: Path, target_key: str) -> Path:
    spec = TARGETS[target_key]
    matches = []
    for folder in root.iterdir():
        if not folder.is_dir() or not folder.name.startswith(spec["artifact_prefix"]):
            continue
        metadata_path = folder / "target-metadata.json"
        if metadata_path.is_file():
            metadata = json.loads(metadata_path.read_text(encoding="utf-8"))
            if metadata.get("target") == target_key:
                matches.append(folder)
    if len(matches) != 1:
        raise SystemExit(f"{target_key}: expected one target artifact directory, found {len(matches)}")
    return matches[0]


def verify_clean_checkout(repo: Path) -> None:
    try:
        status = subprocess.check_output(
            ["git", "-C", str(repo), "status", "--porcelain", "--untracked-files=all"],
            text=True,
        )
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"cannot verify source checkout status: {error}")
    unexpected = []
    for line in status.splitlines():
        path = line[3:].split(" -> ")[-1]
        if path.split("/", 1)[0] not in EXCLUDED_DIRS:
            unexpected.append(line)
    if unexpected:
        raise SystemExit(
            "source checkout contains modified or untracked source files: "
            + "; ".join(unexpected[:10])
        )


def write_zip_entry(archive: zipfile.ZipFile, name: str, data: bytes, mode: int = 0o100644) -> None:
    info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
    info.create_system = 3
    info.external_attr = mode << 16
    info.compress_type = zipfile.ZIP_DEFLATED
    archive.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)


def add_source_tree(archive: zipfile.ZipFile, source: Path) -> None:
    for path in sorted(source.rglob("*")):
        relative = path.relative_to(source)
        if any(part in EXCLUDED_DIRS for part in relative.parts):
            continue
        if relative.as_posix() in EXCLUDED_FILES:
            continue
        if path.is_file() and not path.is_symlink():
            executable = bool(path.stat().st_mode & 0o111)
            mode = 0o100755 if executable else 0o100644
            write_zip_entry(archive, (Path("CT") / relative).as_posix(), path.read_bytes(), mode)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo-root", type=Path, required=True)
    parser.add_argument("--artifacts-dir", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--ref", required=True)
    parser.add_argument("--branch", default="")
    parser.add_argument("--version", required=True)
    parser.add_argument("--build-type", choices=("development", "stable", "stable-dry-run"), required=True)
    parser.add_argument("--repository", required=True)
    parser.add_argument("--workflow", required=True)
    parser.add_argument("--run-id", required=True)
    parser.add_argument("--run-number", required=True)
    parser.add_argument("--run-attempt", required=True)
    parser.add_argument("--run-url", required=True)
    parser.add_argument("--arduino-core-version", required=True)
    parser.add_argument("--partition", default="min_spiffs")
    parser.add_argument("--native-tests", choices=("passed",), required=True)
    parser.add_argument("--boundary-check", choices=("passed",), required=True)
    parser.add_argument("--physical-status", choices=("not_tested", "passed", "failed"), default="not_tested")
    args = parser.parse_args()

    repo = args.repo_root.resolve()
    output = args.output_dir.resolve()
    if output.exists() and any(output.iterdir()):
        raise SystemExit(f"delivery output directory must be empty: {output}")
    verify_clean_checkout(repo)
    output.mkdir(parents=True, exist_ok=True)
    if not re.fullmatch(r"[0-9a-f]{40}", args.commit):
        raise SystemExit("CT source commit must be a full 40-character lowercase Git SHA")
    try:
        checkout_sha = subprocess.check_output(
            ["git", "-C", str(repo), "rev-parse", "HEAD"], text=True
        ).strip()
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"cannot verify source checkout commit: {error}")
    if checkout_sha != args.commit:
        raise SystemExit(f"source checkout SHA mismatch: expected {args.commit}, got {checkout_sha}")
    actual_version = read_ct_version(repo)
    verify_ota_writer_contract(repo)
    validate_version_identity(args.build_type, args.version, args.ref, actual_version)
    build_id = args.commit[:8]

    targets = []
    staged_header = None
    staged_sketch = None
    arduino_cli_version = None
    for target_key, spec in TARGETS.items():
        folder = find_target_artifact(args.artifacts_dir, target_key)
        metadata = json.loads((folder / "target-metadata.json").read_text(encoding="utf-8"))
        expected = {
            "source_commit": args.commit,
            "ct_version": args.version,
            "target": target_key,
            "board": spec["board"],
            "fqbn": spec["fqbn"],
            "partition": args.partition,
            "arduino_core_version": args.arduino_core_version,
            "image_type": "ota_application",
            "build_result": "success",
        }
        for key, value in expected.items():
            if metadata.get(key) != value:
                raise SystemExit(f"{target_key}: target metadata mismatch for {key}")
        current_cli = metadata.get("arduino_cli_version")
        if not current_cli:
            raise SystemExit(f"{target_key}: Arduino CLI version is missing from build metadata")
        if arduino_cli_version is None:
            arduino_cli_version = current_cli
        elif current_cli != arduino_cli_version:
            raise SystemExit("target builds used different Arduino CLI versions")
        images = sorted(folder.glob("*.ino.bin"))
        if len(images) != 1:
            raise SystemExit(f"{target_key}: expected exactly one Arduino sketch .ino.bin, found {len(images)}")
        verify_ota_image(images[0], spec["chip_id"])
        header_path = folder / "ct_build_info.h"
        if not header_path.is_file():
            raise SystemExit(f"{target_key}: generated CT build-info header is missing")
        header_bytes = header_path.read_bytes()
        header_text = header_bytes.decode("utf-8")
        if args.commit not in header_text:
            raise SystemExit(f"{target_key}: generated header does not identify the expected full source SHA")
        sketch_path = folder / "ct_transition_v0_1.ino"
        if not sketch_path.is_file():
            raise SystemExit(f"{target_key}: staged CT sketch is missing from the target artifact")
        sketch_bytes = sketch_path.read_bytes()
        sketch_text = sketch_bytes.decode("utf-8")
        version_match = re.search(r'FIRMWARE_VERSION\s*=\s*"([^"]+)"', sketch_text)
        if not version_match or version_match.group(1) != args.version:
            raise SystemExit(f"{target_key}: staged sketch does not contain the effective CT version")
        if staged_sketch is None:
            staged_sketch = sketch_bytes
        elif staged_sketch != sketch_bytes:
            raise SystemExit("target builds do not share the same staged CT sketch/version")
        if staged_header is None:
            staged_header = header_bytes
        elif staged_header != header_bytes:
            raise SystemExit("target builds do not share the same generated CT build-info header")

        filename = f"CT-v{args.version}_{spec['board']}_{build_id}.bin"
        destination = output / filename
        shutil.copy2(images[0], destination)
        if destination.stat().st_size == 0:
            raise SystemExit(f"{target_key}: copied firmware is empty")
        digest = sha256(destination)
        resource_profile = folder / "resource-profile.txt"
        targets.append({
            "target": target_key,
            "board": spec["board"],
            "fqbn": spec["fqbn"],
            "partition_scheme": args.partition,
            "build_result": "passed",
            "firmware": {
                "filename": filename,
                "size_bytes": destination.stat().st_size,
                "sha256": digest,
                "image_type": "OTA application image",
                "source_commit": args.commit,
            },
            "compile_resource_profile": (
                resource_profile.read_text(encoding="utf-8").splitlines()
                if resource_profile.is_file() else []
            ),
        })

    staged_dir = output / "staged-source" / "ct_transition_v0_1"
    staged_dir.mkdir(parents=True, exist_ok=True)
    project_source = repo / "projects/ct_transition_v0_1"
    for source in project_source.iterdir():
        if source.is_file():
            shutil.copy2(source, staged_dir / source.name)
    set_staged_version(staged_dir / "ct_transition_v0_1.ino", actual_version, args.version)
    if (staged_sketch is None or (staged_dir / "ct_transition_v0_1.ino").read_bytes() != staged_sketch):
        raise SystemExit("SOURCE ZIP staged sketch does not exactly match both compiled target inputs")
    (staged_dir / "ct_build_info.h").write_bytes(staged_header)

    manifest = {
        "schema_version": 1,
        "product": "CT",
        "ct_version": args.version,
        "source_version": actual_version,
        "build_type": args.build_type,
        "source": {
            "repository_url": "https://github.com/igor365days/CT",
            "repository": args.repository,
            "requested_ref": args.ref,
            "branch_or_tag": args.branch or args.ref,
            "full_commit_sha": args.commit,
            "build_id": build_id,
        },
        "ci": {
            "provider": "GitHub Actions",
            "workflow": args.workflow,
            "run_id": args.run_id,
            "run_number": args.run_number,
            "run_attempt": args.run_attempt,
            "run_url": args.run_url,
            "created_at_utc": datetime.now(timezone.utc).isoformat(),
        },
        "toolchain": {
            "arduino_cli": arduino_cli_version,
            "arduino_esp32_core": args.arduino_core_version,
            "partition_scheme": args.partition,
        },
        "targets": targets,
        "source_archive": {
            "filename": f"CT-v{args.version}_SOURCE_{build_id}.zip",
            "source_commit": args.commit,
        },
        "validation": {
            "native_tests": args.native_tests,
            "standalone_boundary": args.boundary_check,
            "both_target_builds": "passed",
            "ota_image_magic_and_chip_id": "passed",
            "ota_writer_contract": "passed",
            "source_archive_integrity": "passed",
            "sha256_recalculation": "passed",
            "physical_hardware": args.physical_status,
        },
    }

    source_zip = output / manifest["source_archive"]["filename"]
    with zipfile.ZipFile(source_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        add_source_tree(archive, repo)
        for path in sorted(staged_dir.rglob("*")):
            if path.is_file():
                write_zip_entry(
                    archive,
                    (Path("BUILD/ct_transition_v0_1") / path.relative_to(staged_dir)).as_posix(),
                    path.read_bytes(),
                    0o100644,
                )
        embedded_manifest = json.loads(json.dumps(manifest))
        embedded_manifest["ci"].pop("created_at_utc", None)
        write_zip_entry(
            archive,
            "BUILD/manifest.json",
            (json.dumps(embedded_manifest, ensure_ascii=False, indent=2) + "\n").encode("utf-8"),
        )
        write_zip_entry(archive, "BUILD/README.md", f"""# CT reproducible source package

This archive contains standalone CT only. No concrete APPLICATION source or binding is included.

- CT version: {args.version}
- CT source version: {actual_version}
- Full source SHA: {args.commit}
- Build ID: {build_id}
- Arduino CLI: {arduino_cli_version}
- Espressif Arduino core: {args.arduino_core_version}
- Partition scheme: {args.partition}
- Targets: ESP32-C3 and Classic ESP32

## Rebuild

Install the recorded Arduino CLI and Espressif Arduino core versions. Open
BUILD/ct_transition_v0_1 in Arduino IDE, or run the following commands:

    arduino-cli compile --fqbn esp32:esp32:esp32c3:PartitionScheme=min_spiffs BUILD/ct_transition_v0_1
    arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs BUILD/ct_transition_v0_1

The staged FIRMWARE_VERSION literal in BUILD/ct_transition_v0_1/ct_transition_v0_1.ino
records the effective stable/development version. The generated ct_build_info.h
records the exact source commit and CI build identity. The complete
original repository, tests, scripts, CI definitions and documentation are under
CT/. The firmware files delivered beside this archive are application-only
OTA images; they are not full-flash images.

## Upload

For USB upload, select the matching board and serial port in Arduino IDE and
use Upload. With Arduino CLI, run the matching command:

    arduino-cli upload --fqbn esp32:esp32:esp32c3:PartitionScheme=min_spiffs --port SERIAL_PORT BUILD/ct_transition_v0_1
    arduino-cli upload --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs --port SERIAL_PORT BUILD/ct_transition_v0_1

For an already running controller, use the supplied board-specific OTA BIN
through the controller's authenticated OTA update page. Do not upload a merged
or full-flash image through the OTA page.
""".encode("utf-8"))
    with zipfile.ZipFile(source_zip) as archive:
        bad = archive.testzip()
        if bad:
            raise SystemExit(f"source ZIP integrity check failed at {bad}")
        names = archive.namelist()
        if not any(name.startswith("CT/projects/ct_transition_v0_1/") for name in names):
            raise SystemExit("source ZIP does not contain the CT firmware source")
        if not any(name.startswith("BUILD/ct_transition_v0_1/") for name in names):
            raise SystemExit("source ZIP does not contain the generated reproducible build sketch")
        if any("ScalePrinter" in name or "scaleprinter" in name for name in names):
            raise SystemExit("APPLICATION source detected in standalone CT source ZIP")
    shutil.rmtree(output / "staged-source")

    manifest["source_archive"]["size_bytes"] = source_zip.stat().st_size
    manifest["source_archive"]["sha256"] = sha256(source_zip)
    manifest_path = output / f"CT-v{args.version}_BUILD-MANIFEST_{build_id}.json"
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    report_path = output / f"CT-v{args.version}_VERIFICATION_{build_id}.md"
    report_path.write_text(f"""# CT delivery verification

- CT version: {args.version} ({args.build_type})
- Source commit: {args.commit}
- Build ID: {build_id}
- CI run: {args.run_url}
- Native tests: **{args.native_tests}**
- Standalone source boundary: **{args.boundary_check}**
- ESP32-C3 build and OTA image check: **passed**
- Classic ESP32 build and OTA image check: **passed**
- Source ZIP integrity and contents: **passed**
- SHA-256 recalculation: **passed**
- Physical hardware validation: **{args.physical_status}**

Both firmware images were produced from the same full CT commit. The BIN files are
Arduino sketch application images (.ino.bin) and their ESP image headers were
checked against the target chip IDs. They are OTA application images, not merged
or full-flash images. Physical operation is not established by CI.
""", encoding="utf-8")

    checksum_paths = sorted(
        path for path in output.iterdir()
        if path.is_file() and path.name != "SHA256SUMS.txt"
    )
    checksum_file = output / "SHA256SUMS.txt"
    checksum_file.write_text(
        "".join(f"{sha256(path)}  {path.name}\n" for path in checksum_paths),
        encoding="utf-8",
    )
    checksum_map = {
        line.split(maxsplit=1)[1]: line.split()[0]
        for line in checksum_file.read_text(encoding="utf-8").splitlines()
    }
    for path in checksum_paths:
        if sha256(path) != checksum_map.get(path.name):
            raise SystemExit(f"SHA-256 verification failed: {path.name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
