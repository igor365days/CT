#!/usr/bin/env python3
"""Validate localization catalogs and generate deterministic firmware resources."""
from __future__ import annotations
import argparse
import json
import re
import sys
from pathlib import Path

KEY_RE = re.compile(r"^[a-z][a-z0-9_]*(?:\.[a-z][a-z0-9_]*)+$")
LOCALE_RE = re.compile(r"^[a-z]{2}(?:-[A-Z]{2})?$")
PLACEHOLDER_RE = re.compile(r"\{([a-zA-Z_][a-zA-Z0-9_]*)\}")

def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON property: {key}")
        result[key] = value
    return result

def load_catalog(path: Path):
    try:
        data = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_object)
    except (OSError, UnicodeError, json.JSONDecodeError, ValueError) as exc:
        raise ValueError(f"{path}: {exc}") from exc
    if not isinstance(data, dict) or data.get("schema_version") != 1:
        raise ValueError(f"{path}: schema_version must be 1")
    namespace = data.get("namespace")
    if not isinstance(namespace, str) or not re.fullmatch(r"[a-z][a-z0-9_]*", namespace):
        raise ValueError(f"{path}: invalid namespace")
    locales = data.get("locales")
    if not isinstance(locales, list) or not locales or any(
        not isinstance(x, str) or not LOCALE_RE.fullmatch(x) for x in locales
    ) or len(set(locales)) != len(locales):
        raise ValueError(f"{path}: locales must be unique locale codes")
    if "en" not in locales:
        raise ValueError(f"{path}: English (en) must be declared")
    messages = data.get("messages")
    if not isinstance(messages, dict) or not messages:
        raise ValueError(f"{path}: messages must be a non-empty object")
    normalized = {}
    for key, entry in messages.items():
        if not isinstance(key, str) or not KEY_RE.fullmatch(key) or not key.startswith(namespace + "."):
            raise ValueError(f"{path}: invalid key or namespace mismatch: {key}")
        if not isinstance(entry, dict):
            raise ValueError(f"{path}: {key}: message must be an object")
        unknown = set(entry) - set(locales) - {"source"}
        if unknown:
            raise ValueError(f"{path}: {key}: undeclared locales: {sorted(unknown)}")
        if not isinstance(entry.get("en"), str) or not entry["en"].strip():
            raise ValueError(f"{path}: {key}: non-empty English translation is required")
        source = entry.get("source")
        if source is not None and (not isinstance(source, str) or not source or "\x00" in source):
            raise ValueError(f"{path}: {key}: source must be a non-empty string without NUL")
        base = sorted(PLACEHOLDER_RE.findall(entry["en"]))
        for locale, value in entry.items():
            if locale == "source":
                continue
            if not isinstance(value, str) or not value.strip() or "\x00" in value:
                raise ValueError(f"{path}: {key}: {locale} translation must be a non-empty string without NUL")
            if sorted(PLACEHOLDER_RE.findall(value)) != base:
                raise ValueError(f"{path}: {key}: placeholder mismatch in {locale}")
        normalized[key] = entry
    return namespace, locales, normalized

def c_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=False)

def generate(catalogs, requested):
    if not requested or "en" not in requested or len(set(requested)) != len(requested):
        raise ValueError("--locales must contain en exactly once")
    if any(not isinstance(locale, str) or not LOCALE_RE.fullmatch(locale) for locale in requested):
        raise ValueError("--locales contains an invalid locale code")
    selected = ["en"] + [x for x in requested if x != "en"]
    records = {}
    source_to_key = {}
    namespaces = set()
    for path, (namespace, locales, messages) in catalogs.items():
        missing_locales = set(selected) - set(locales)
        if missing_locales:
            raise ValueError(f"{path}: selected locales are not declared: {sorted(missing_locales)}")
        for key, entry in messages.items():
            if key in records:
                raise ValueError(f"duplicate localization key across catalogs: {key}")
            records[key] = {locale: entry.get(locale, entry["en"]) for locale in selected}
            source = entry.get("source")
            if source is not None:
                previous = source_to_key.get(source)
                if previous is not None:
                    raise ValueError(f"duplicate localization source alias {source!r}: {previous} and {key}")
                source_to_key[source] = key
            records[key]["source"] = source
        if namespace in namespaces:
            raise ValueError(f"duplicate localization namespace across catalogs: {namespace}")
        namespaces.add(namespace)
    ordered = dict(sorted(records.items()))
    js = [
        "// Generated from localization catalogs. Do not edit.",
        "(function(){",
        "const messages=Object.freeze(" + json.dumps(ordered, ensure_ascii=False, separators=(",", ":")) + ");",
        "window.CT_LOCALIZATION=Object.freeze({locales:" + json.dumps(selected) + ",messages:messages});",
        "window.CT_UI_LANGUAGE=window.CT_UI_LANGUAGE||'en';",
        "window.commonTranslateKey=function(key){const item=messages[key];if(!item)return key;return item[window.CT_UI_LANGUAGE]||item.en;};",
        "const sourceToKey=Object.create(null);const sourceEntries=[];",
        "for(const key of Object.keys(messages)){const source=messages[key].source;if(source){sourceToKey[source]=key;sourceEntries.push([source,key]);}}",
        "sourceEntries.sort((a,b)=>b[0].length-a[0].length);",
        "window.commonTranslateSource=function(source){if(typeof source!=='string')return source;const exact=sourceToKey[source];if(exact)return window.commonTranslateKey(exact);let out=source;for(const entry of sourceEntries){const from=entry[0];if(from&&out.includes(from)){const to=window.commonTranslateKey(entry[1]);if(to!==from)out=out.split(from).join(to);}}return out;};",
        "window.commonTranslate=window.commonTranslateSource;",
        "})();",
        ""
    ]
    js_text = "\n".join(js)
    # Legacy source aliases are consumed by the browser compatibility translator.
    # They are already embedded in CT_LOCALIZATION_JS below, so do not duplicate
    # their strings in the C++ PROGMEM lookup table.
    cpp_records = {
        key: values for key, values in ordered.items() if ".legacy." not in key
    }
    cpp = [
        "// Generated from localization catalogs. Do not edit.",
        "#pragma once", "#include <stddef.h>", "#include <pgmspace.h>",
        "struct CtLocalizationRecord { const char* key; const char* values[" + str(len(selected)) + "]; };",
        "static const size_t CT_LOCALIZATION_COUNT = " + str(len(cpp_records)) + ";",
        "static const size_t CT_LOCALIZATION_LANGUAGE_COUNT = " + str(len(selected)) + ";",
        "static const char* const CT_LOCALIZATION_LANGUAGES[] PROGMEM = {" + ", ".join(c_string(x) for x in selected) + "};",
        "static const CtLocalizationRecord CT_LOCALIZATION_RECORDS[] PROGMEM = {"
    ]
    for key, values in cpp_records.items():
        cpp.append("  {" + c_string(key) + ", {" +
                   ", ".join(c_string(values[x]) for x in selected) + "}},")
    cpp += ["};", "static const char CT_LOCALIZATION_JS[] PROGMEM = " + c_string(js_text) + ";", ""]
    return "\n".join(cpp), js_text

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--catalog", action="append", required=True, type=Path)
    parser.add_argument("--locales", default="en")
    parser.add_argument("--output-cpp", type=Path)
    parser.add_argument("--output-js", type=Path)
    parser.add_argument("--check-only", action="store_true")
    args = parser.parse_args()
    try:
        requested = [x.strip() for x in args.locales.split(",") if x.strip()]
        if not requested or "en" not in requested or len(set(requested)) != len(requested):
            raise ValueError("--locales must contain en exactly once")
        catalogs = {path: load_catalog(path) for path in args.catalog}
        cpp, js = generate(catalogs, requested)
        if not args.check_only:
            if not args.output_cpp or not args.output_js:
                raise ValueError("--output-cpp and --output-js are required unless --check-only")
            args.output_cpp.parent.mkdir(parents=True, exist_ok=True)
            args.output_js.parent.mkdir(parents=True, exist_ok=True)
            args.output_cpp.write_text(cpp, encoding="utf-8", newline="\n")
            args.output_js.write_text(js, encoding="utf-8", newline="\n")
        print(f"Localization OK: {sum(len(x[2]) for x in catalogs.values())} messages; locales={','.join(requested)}")
        return 0
    except ValueError as exc:
        print(f"Localization error: {exc}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    raise SystemExit(main())
