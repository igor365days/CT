#!/usr/bin/env python3
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from struct import pack_into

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


if __name__ == "__main__":
    unittest.main()
