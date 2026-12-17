# CT and APPLICATION localization

## Ownership and default locale

CT owns the localization runtime, active locale, persistence, fallback behavior, and public API. Each APPLICATION owns its own catalog in its own repository. APPLICATION-specific strings and catalogs must not be added to the standalone CT product.

English (`en`) is the mandatory default locale and fallback. Every key must have a non-empty English value. A missing translation in another selected locale falls back to English. A missing English value is a build error; source text must never silently become the fallback.

## Catalog format

Catalogs are UTF-8 JSON source files stored in the owning repository under `localization/`. Each catalog declares schema version, namespace, default locale, supported locales, and messages:

```json
{
  "schema_version": 1,
  "namespace": "ct",
  "default_locale": "en",
  "locales": ["en", "uk", "ru"],
  "messages": {
    "ct.status.title": {
      "en": "Controller status",
      "uk": "Стан контролера",
      "ru": "Состояние контроллера"
    }
  }
}
```

Keys are stable identifiers, not source-language phrases. CT keys use the `ct.` namespace. An APPLICATION uses its own stable namespace, for example `scaleprinter.`. Catalogs are merged only for the selected firmware composition. Duplicate keys across catalogs are rejected.

Named placeholders use `{name}` syntax. Every translation of a key must contain exactly the same placeholder names as its English value. Pluralization and rich-text interpolation are intentionally not part of schema version 1; add them only with a separately specified, tested contract.

## Build-time generation

Run:

```sh
python3 tools/build_localization.py \
  --catalog localization/ct.json \
  --locales en,uk,ru \
  --cpp-output build/ct_localization_generated.h
```

For an APPLICATION composition, pass the CT catalog and the selected APPLICATION catalog as separate repeated `--catalog` arguments. The output contains:
- a compact flat C++ lookup table intended for flash-resident firmware use;
- a JavaScript catalog generated from the same validated source data.

The firmware must not parse source JSON at runtime. The build must include only selected locales and catalogs belonging to the selected composition. The selected locale list must always include English.

## Validation

The generator rejects malformed UTF-8/JSON, duplicate JSON properties, duplicate localization keys across catalogs, invalid namespaces and locale identifiers, missing English values, empty/NUL-containing strings, and mismatched named placeholders. CI runs the generator's native regression tests and validates the CT catalog.

## Implementation status

The catalog schema, generator, and native validation are the first implementation layer. The existing COMMON phrase-based translator remains temporarily for compatibility. Runtime lookup/API integration, migration of existing CT UI strings to stable keys, selected-locale UI filtering, and APPLICATION catalog registration are subsequent steps. Do not claim that an existing page is fully localized until its strings have been migrated and tested.
