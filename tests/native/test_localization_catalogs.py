#!/usr/bin/env python3
import json
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools/localization/build_catalogs.py"
CATALOG = ROOT / "localization/ct.json"

class LocalizationCatalogTests(unittest.TestCase):
    def run_tool(self, catalog, locales="en,uk"):
        return subprocess.run(
            ["python3", str(TOOL), "--catalog", str(catalog),
             "--locales", locales, "--check-only"],
            text=True, capture_output=True
        )

    def test_repository_catalog_is_valid(self):
        result = self.run_tool(CATALOG)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_english_is_mandatory(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        del data["messages"]["ct.localization.language.english"]["en"]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            self.assertNotEqual(self.run_tool(path).returncode, 0)

    def test_placeholder_sets_must_match(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        data["messages"]["ct.localization.language.english"]["en"] = "Hello {name}"
        data["messages"]["ct.localization.language.english"]["uk"] = "Вітаю"
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            result = self.run_tool(path)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("placeholder mismatch", result.stderr)

    def test_duplicate_keys_across_catalogs_are_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            second = Path(tmp) / "duplicate.json"
            second.write_text(CATALOG.read_text(encoding="utf-8"), encoding="utf-8")
            result = subprocess.run(
                ["python3", str(TOOL), "--catalog", str(CATALOG),
                 "--catalog", str(second), "--locales", "en,uk", "--check-only"],
                text=True, capture_output=True
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("duplicate localization key", result.stderr)

    def test_catalog_namespaces_must_be_unique(self):
        with tempfile.TemporaryDirectory() as tmp:
            second = Path(tmp) / "second.json"
            second.write_text(json.dumps({
                "schema_version": 1,
                "namespace": "ct",
                "locales": ["en"],
                "messages": {"ct.additional.message": {"en": "Additional"}}
            }), encoding="utf-8")
            result = subprocess.run(
                ["python3", str(TOOL), "--catalog", str(CATALOG),
                 "--catalog", str(second), "--locales", "en", "--check-only"],
                text=True, capture_output=True
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("duplicate localization namespace", result.stderr)

    def test_generator_falls_back_to_english(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        del data["messages"]["ct.localization.language.english"]["ru"]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "partial.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            cpp = Path(tmp) / "out.h"
            js = Path(tmp) / "out.js"
            result = subprocess.run(
                ["python3", str(TOOL), "--catalog", str(path), "--locales", "en,ru",
                 "--output-cpp", str(cpp), "--output-js", str(js)],
                text=True, capture_output=True
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            generated = js.read_text(encoding="utf-8")
            self.assertIn(
                '"ct.localization.language.english":{"en":"English","ru":"English","source":"English"}',
                generated,
                "missing Russian translation must resolve to the English value"
            )
            self.assertNotIn('"uk":', generated)

if __name__ == "__main__":
    unittest.main()
