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

    def test_ct_and_application_catalogs_are_composed(self):
        application = {
            "schema_version": 1,
            "namespace": "sample_app",
            "locales": ["en", "uk", "ru"],
            "messages": {
                "sample_app.page.title": {
                    "en": "Sample application",
                    "uk": "Тестовий застосунок"
                },
                "sample_app.action.save": {
                    "en": "Save",
                    "uk": "Зберегти",
                    "ru": "Сохранить"
                }
            }
        }
        with tempfile.TemporaryDirectory() as tmp:
            app_path = Path(tmp) / "application.json"
            cpp = Path(tmp) / "combined.h"
            js = Path(tmp) / "combined.js"
            app_path.write_text(json.dumps(application, ensure_ascii=False), encoding="utf-8")
            result = subprocess.run(
                ["python3", str(TOOL), "--catalog", str(CATALOG),
                 "--catalog", str(app_path), "--locales", "en,uk,ru",
                 "--output-cpp", str(cpp), "--output-js", str(js)],
                text=True, capture_output=True
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            generated_cpp = cpp.read_text(encoding="utf-8")
            generated_js = js.read_text(encoding="utf-8")
            ct = json.loads(CATALOG.read_text(encoding="utf-8"))
            ct_runtime_count = sum(1 for key in ct["messages"] if ".legacy." not in key)
            self.assertIn(f"CT_LOCALIZATION_COUNT = {ct_runtime_count + 2}", generated_cpp)
            self.assertIn("sample_app.page.title", generated_cpp)
            self.assertIn("sample_app.action.save", generated_cpp)
            self.assertIn('"sample_app.page.title"', generated_js)
            self.assertIn('"sample_app.action.save"', generated_js)
            self.assertIn('"ru":"Sample application"', generated_js)
            self.assertIn('locales:["en", "uk", "ru"]', generated_js)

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


    def test_selected_locales_must_be_declared_by_catalog(self):
        result = self.run_tool(CATALOG, locales="en,fr")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("selected locales are not declared", result.stderr)

    def test_selected_locale_codes_must_be_valid(self):
        result = self.run_tool(CATALOG, locales="en,not_a_locale")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("invalid locale code", result.stderr)

    def test_nul_in_translation_is_rejected(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        data["messages"]["ct.localization.language.english"]["uk"] = "bad\x00text"
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "nul.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            result = self.run_tool(path)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("without NUL", result.stderr)

    def test_nul_in_source_alias_is_rejected(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        data["messages"]["ct.localization.language.english"]["source"] = "bad\x00alias"
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "nul-source.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            result = self.run_tool(path)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("without NUL", result.stderr)

    def test_duplicate_source_aliases_are_rejected(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        data["messages"]["ct.localization.language.ukrainian"]["source"] = "English"
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "duplicate-source.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            result = self.run_tool(path)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("duplicate localization source alias", result.stderr)

    def test_legacy_aliases_are_browser_only(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        legacy_keys = [key for key in data["messages"] if ".legacy." in key]
        runtime_keys = [key for key in data["messages"] if ".legacy." not in key]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "catalog.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            cpp = Path(tmp) / "out.h"
            js = Path(tmp) / "out.js"
            result = subprocess.run(
                [ "python3", str(TOOL), "--catalog", str(path), "--locales", "en,uk,ru",
                  "--output-cpp", str(cpp), "--output-js", str(js) ],
                text=True, capture_output=True
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            generated_cpp = cpp.read_text(encoding="utf-8")
            generated_js = js.read_text(encoding="utf-8")
            cpp_records = generated_cpp.split("static const char CT_LOCALIZATION_JS", 1)[0]
            self.assertIn(f"CT_LOCALIZATION_COUNT = {len(runtime_keys)}", cpp_records)
            for key in runtime_keys:
                self.assertIn(key, cpp_records)
            for key in legacy_keys:
                self.assertNotIn(key, cpp_records)
                self.assertIn(json.dumps(key, ensure_ascii=False), generated_js)


    def test_en_uk_generation_excludes_russian_resources(self):
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "catalog.json"
            path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
            cpp = Path(tmp) / "out.h"
            js = Path(tmp) / "out.js"
            result = subprocess.run(
                ["python3", str(TOOL), "--catalog", str(path), "--locales", "en,uk",
                 "--output-cpp", str(cpp), "--output-js", str(js)],
                text=True, capture_output=True
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            generated_cpp = cpp.read_text(encoding="utf-8")
            generated_js = js.read_text(encoding="utf-8")
            self.assertIn('CT_LOCALIZATION_LANGUAGE_COUNT = 2', generated_cpp)
            self.assertIn('locales:["en", "uk"]', generated_js)
            self.assertNotIn('"ru":', generated_js)

if __name__ == "__main__":
    unittest.main()
