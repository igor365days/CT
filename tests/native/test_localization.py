#!/usr/bin/env python3
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools" / "build_localization.py"


def run(catalog, locales="en,uk,ru"):
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp) / "catalog.json"
        output = Path(tmp) / "generated.h"
        source.write_text(json.dumps(catalog, ensure_ascii=False), encoding="utf-8")
        result = subprocess.run(
            [sys.executable, str(TOOL), "--catalog", str(source),
             "--locales", locales, "--cpp-output", str(output)],
            capture_output=True, text=True
        )
        generated = output.read_text(encoding="utf-8") if result.returncode == 0 else ""
        return result, generated


def base():
    return {
        "schema_version": 1, "namespace": "ct", "default_locale": "en",
        "locales": ["en", "uk", "ru"],
        "messages": {"ct.test.value": {"en": "Value {count}", "uk": "Значення {count}", "ru": "Значение {count}"}}
    }


def expect_failure(mutator, fragment):
    data = base()
    mutator(data)
    result, _ = run(data)
    assert result.returncode != 0, result.stdout
    assert fragment in result.stderr, result.stderr


def main():
    result, generated = run(base())
    assert result.returncode == 0, result.stderr
    assert '"ct.test.value"' in generated
    assert '"en"' in generated and '"uk"' in generated and '"ru"' in generated
    assert "window.ctTranslate" in generated
    assert "Value {count}" in generated

    result, generated = run(base(), "en,uk")
    assert result.returncode == 0, result.stderr
    assert '"ru"' not in generated
    assert '"uk"' in generated

    expect_failure(lambda d: d.update(default_locale="ru"), "default_locale must be en")
    expect_failure(lambda d: d["messages"]["ct.test.value"].pop("en"), "English translation is required")
    expect_failure(lambda d: d["messages"]["ct.test.value"].update(uk="Значення"), "placeholders")
    expect_failure(lambda d: d["messages"].update({"other.value": {"en": "Bad"}}), "namespace prefix")
    expect_failure(lambda d: d["messages"]["ct.test.value"].update(fr="Valeur"), "not declared")
    expect_failure(lambda d: d.update(locales=["uk", "ru"]), "must contain en")

    # Duplicate JSON properties are rejected instead of silently taking the last value.
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp) / "duplicate.json"
        source.write_text('{"schema_version":1,"schema_version":1}', encoding="utf-8")
        output = Path(tmp) / "generated.h"
        result = subprocess.run(
            [sys.executable, str(TOOL), "--catalog", str(source),
             "--cpp-output", str(output)], capture_output=True, text=True
        )
        assert result.returncode != 0 and "duplicate JSON property" in result.stderr

    print("Localization catalog tests passed")


if __name__ == "__main__":
    main()
