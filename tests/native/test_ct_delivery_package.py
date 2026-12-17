#!/usr/bin/env python3
import json
import os
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from struct import pack_into
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import package_ct_delivery as delivery


class CTDeliveryTests(unittest.TestCase):
    def make_image(self, chip_id):
        data = bytearray(32)
        data[0] = 0xE9
        data[1] = 1
        pack_into("<H", data, 12, chip_id)
        return data

    def test_accepts_classic_esp32_application_image(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "classic.ino.bin"
            path.write_bytes(self.make_image(0))
            delivery.verify_ota_image(path, 0)

    def test_accepts_esp32_c3_application_image(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "c3.ino.bin"
            path.write_bytes(self.make_image(5))
            delivery.verify_ota_image(path, 5)

    def test_rejects_wrong_target_chip_id(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "wrong.ino.bin"
            path.write_bytes(self.make_image(0))
            with self.assertRaises(SystemExit):
                delivery.verify_ota_image(path, 5)

    def test_rejects_non_esp_image(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.bin"
            path.write_bytes(b"not an ESP image" + bytes(32))
            with self.assertRaises(SystemExit):
                delivery.verify_ota_image(path, 0)

    def test_reads_canonical_version_from_ct_header(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            header = root / "projects/ct_transition_v0_1/ct_transition_v0_1.ino"
            header.parent.mkdir(parents=True)
            header.write_text('const char* FIRMWARE_VERSION = "1.2.3";\n', encoding="utf-8")
            self.assertEqual(delivery.read_ct_version(root), "1.2.3")

    def test_source_archive_excludes_git_and_build_caches(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "source"
            root.mkdir()
            (root / ".git").mkdir()
            (root / ".git/config").write_text("private")
            (root / "build").mkdir()
            (root / "build/output.bin").write_bytes(b"x")
            (root / "projects").mkdir()
            (root / "projects/ct.ino").write_text("CT")
            workflow = root / ".github/workflows"
            workflow.mkdir(parents=True)
            (workflow / "scaleprinter-integration.yml").write_text("external application binding")
            archive_path = Path(tmp) / "source.zip"
            with zipfile.ZipFile(archive_path, "w") as archive:
                delivery.add_source_tree(archive, root)
            with zipfile.ZipFile(archive_path) as archive:
                names = archive.namelist()
            self.assertIn("CT/projects/ct.ino", names)
            self.assertFalse(any(".git/" in name or "build/" in name for name in names))
            self.assertFalse(any("scaleprinter" in name.lower() for name in names))

    def test_rejects_dirty_source_checkout(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.run(["git", "init", "-b", "main", str(root)], check=True, capture_output=True)
            subprocess.run(["git", "-C", str(root), "config", "user.name", "CT tests"], check=True)
            subprocess.run(["git", "-C", str(root), "config", "user.email", "ct-tests@example.invalid"], check=True)
            source = root / "README.md"
            source.write_text("clean", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
            subprocess.run(["git", "-C", str(root), "commit", "-m", "source"], check=True, capture_output=True)
            source.write_text("modified", encoding="utf-8")
            with self.assertRaises(SystemExit):
                delivery.verify_clean_checkout(root)

    def test_stable_dry_run_uses_canonical_version_without_a_tag(self):
        delivery.validate_version_identity(
            "stable-dry-run", "1.2.3", "refs/heads/feat/release-dry-run", "1.2.3"
        )
        delivery.validate_version_identity(
            "stable-dry-run", "1.2.3", "refs/pull/21/merge", "1.2.3"
        )

    def test_stable_dry_run_rejects_tag_ref_or_version_mismatch(self):
        with self.assertRaises(SystemExit):
            delivery.validate_version_identity(
                "stable-dry-run", "1.2.3", "refs/tags/v1.2.3", "1.2.3"
            )
        with self.assertRaises(SystemExit):
            delivery.validate_version_identity(
                "stable-dry-run", "1.2.4", "refs/heads/main", "1.2.3"
            )

    def test_staged_version_is_replaced_without_changing_source_version(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "ct_transition_v0_1.ino"
            path.write_text('const char* FIRMWARE_VERSION = "1.0.0";\n', encoding="utf-8")
            delivery.set_staged_version(path, "1.0.0", "1.0.0-dev")
            self.assertIn('FIRMWARE_VERSION = "1.0.0-dev";', path.read_text(encoding="utf-8"))

    def test_ct_ota_writer_uses_application_partition(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            project = root / "projects/ct_transition_v0_1"
            project.mkdir(parents=True)
            (project / "ct_transition_v0_1.ino").write_text(
                "Update.begin(updateSize, U_FLASH); Update.end(true);", encoding="utf-8"
            )
            delivery.verify_ota_writer_contract(root)

    def test_rejects_missing_ota_application_partition_contract(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            project = root / "projects/ct_transition_v0_1"
            project.mkdir(parents=True)
            (project / "ct_transition_v0_1.ino").write_text(
                "Update.begin(updateSize); Update.end(true);", encoding="utf-8"
            )
            with self.assertRaises(SystemExit):
                delivery.verify_ota_writer_contract(root)


    def test_end_to_end_delivery_generates_matching_files_manifest_and_checksums(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            repo = base / "repo"
            artifacts = base / "artifacts"
            output = base / "delivery"
            project = repo / "projects/ct_transition_v0_1"
            project.mkdir(parents=True)
            artifacts.mkdir()
            source_sketch = (
                'const char* FIRMWARE_VERSION = "1.2.3";\n'
                'void ota() { Update.begin(updateSize, U_FLASH); Update.end(true); }\n'
            )
            (project / "ct_transition_v0_1.ino").write_text(source_sketch, encoding="utf-8")
            (project / "ct_build_info.h").write_text("#pragma once\n", encoding="utf-8")
            workflow = repo / ".github/workflows"
            workflow.mkdir(parents=True)
            generated = repo / "build-src/ct_transition_v0_1"
            generated.mkdir(parents=True)
            (generated / "generated-only.h").write_text("temporary build input", encoding="utf-8")
            (workflow / "scaleprinter-integration.yml").write_text("external integration only", encoding="utf-8")
            (repo / "README.md").write_text("Standalone CT source", encoding="utf-8")
            subprocess.run(["git", "init", "-b", "main", str(repo)], check=True, capture_output=True)
            subprocess.run(["git", "-C", str(repo), "config", "user.name", "CT tests"], check=True)
            subprocess.run(["git", "-C", str(repo), "config", "user.email", "ct-tests@example.invalid"], check=True)
            subprocess.run(["git", "-C", str(repo), "add", "."], check=True)
            subprocess.run(["git", "-C", str(repo), "commit", "-m", "test source"], check=True, capture_output=True)
            commit = subprocess.check_output(
                ["git", "-C", str(repo), "rev-parse", "HEAD"], text=True
            ).strip()
            effective_version = "1.2.3-dev"
            for target_key, spec in delivery.TARGETS.items():
                folder = artifacts / (spec["artifact_prefix"] + commit)
                folder.mkdir()
                image = self.make_image(spec["chip_id"])
                (folder / "ct_transition_v0_1.ino.bin").write_bytes(image)
                (folder / "ct_build_info.h").write_text(
                    f'#define CT_BUILD_COMMIT "{commit}"\n', encoding="utf-8"
                )
                (folder / "ct_transition_v0_1.ino").write_text(
                    source_sketch.replace('"1.2.3"', f'"{effective_version}"'),
                    encoding="utf-8",
                )
                (folder / "resource-profile.txt").write_text(
                    "Sketch uses 100 bytes\nGlobal variables use 20 bytes\n", encoding="utf-8"
                )
                metadata = {
                    "source_commit": commit,
                    "ct_version": effective_version,
                    "target": target_key,
                    "board": spec["board"],
                    "fqbn": spec["fqbn"],
                    "partition": "min_spiffs",
                    "arduino_core_version": "3.3.12",
                    "arduino_cli_version": "arduino-cli Version: 1.2.2",
                    "image_type": "ota_application",
                    "build_result": "success",
                }
                (folder / "target-metadata.json").write_text(
                    json.dumps(metadata), encoding="utf-8"
                )

            argv = [
                "package_ct_delivery.py",
                "--repo-root", str(repo),
                "--artifacts-dir", str(artifacts),
                "--output-dir", str(output),
                "--commit", commit,
                "--ref", "feature/test",
                "--branch", "feature/test",
                "--version", effective_version,
                "--build-type", "development",
                "--repository", "igor365days/CT",
                "--workflow", "CT platform validation and delivery",
                "--run-id", "12345",
                "--run-number", "7",
                "--run-attempt", "1",
                "--run-url", "https://github.com/igor365days/CT/actions/runs/12345",
                "--arduino-core-version", "3.3.12",
                "--partition", "min_spiffs",
                "--native-tests", "passed",
                "--boundary-check", "passed",
                "--physical-status", "not_tested",
            ]
            with patch.object(sys, "argv", argv):
                self.assertEqual(delivery.main(), 0)

            source_zip_path = output / f"CT-v{effective_version}_SOURCE_{commit[:8]}.zip"
            first_source_digest = delivery.sha256(source_zip_path)
            output_repeat = base / "delivery-repeat"
            repeat_argv = list(argv)
            repeat_argv[repeat_argv.index("--output-dir") + 1] = str(output_repeat)
            with patch.object(sys, "argv", repeat_argv):
                self.assertEqual(delivery.main(), 0)
            repeated_source = output_repeat / source_zip_path.name
            self.assertEqual(delivery.sha256(repeated_source), first_source_digest)

            build_id = commit[:8]
            expected = {
                f"CT-v{effective_version}_ESP32_{build_id}.bin",
                f"CT-v{effective_version}_ESP32-C3_{build_id}.bin",
                f"CT-v{effective_version}_SOURCE_{build_id}.zip",
                f"CT-v{effective_version}_BUILD-MANIFEST_{build_id}.json",
                f"CT-v{effective_version}_VERIFICATION_{build_id}.md",
                "SHA256SUMS.txt",
            }
            self.assertEqual({path.name for path in output.iterdir()}, expected)
            manifest_path = output / f"CT-v{effective_version}_BUILD-MANIFEST_{build_id}.json"
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            self.assertEqual(manifest["source"]["full_commit_sha"], commit)
            self.assertEqual(manifest["source_archive"]["sha256"], delivery.sha256(
                output / manifest["source_archive"]["filename"]
            ))
            self.assertEqual(len(manifest["targets"]), 2)
            self.assertTrue(all(item["firmware"]["source_commit"] == commit for item in manifest["targets"]))
            checksums = {
                line.split(maxsplit=1)[1]: line.split()[0]
                for line in (output / "SHA256SUMS.txt").read_text(encoding="utf-8").splitlines()
            }
            for filename, digest in checksums.items():
                self.assertEqual(delivery.sha256(output / filename), digest)
            source_zip = output / manifest["source_archive"]["filename"]
            with zipfile.ZipFile(source_zip) as archive:
                self.assertIsNone(archive.testzip())
                names = archive.namelist()
                self.assertIn("CT/projects/ct_transition_v0_1/ct_transition_v0_1.ino", names)
                self.assertIn("BUILD/ct_transition_v0_1/ct_transition_v0_1.ino", names)
                self.assertFalse(any("scaleprinter" in name.lower() for name in names))
                self.assertFalse(any(name.startswith("CT/build-src/") for name in names))
                staged = archive.read("BUILD/ct_transition_v0_1/ct_transition_v0_1.ino").decode("utf-8")
                self.assertIn('FIRMWARE_VERSION = "1.2.3-dev";', staged)
            self.assertFalse((output / "staged-source").exists())


if __name__ == "__main__":
    unittest.main()
