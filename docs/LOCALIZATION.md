# CT / APPLICATION localization architecture

Status: implementation foundation. The runtime migration is incremental; this document does not claim that all current UI strings have already been migrated.

## Ownership

- CT owns the active UI locale, persistence, locale availability and the public localization runtime.
- CT owns only the `ct.*` catalog.
- Each APPLICATION owns its own namespaced catalog (for example, `scaleprinter.*`) in its own repository.
- APPLICATION UI must use the CT localization API; it must not add a parallel language selector, locale persistence or translation engine.
- Standalone CT includes only the CT catalog. A CT + APPLICATION composition includes CT plus the selected APPLICATION catalog.

## Source catalogs

Catalogs are UTF-8 JSON files stored with the owning source repository:
- CT: `localization/ct.json`
- APPLICATION: `localization/<application>.json`

Keys are stable, lowercase, dot-separated identifiers with an ownership namespace. User-visible text is a value, never an identifier. Catalogs declare their supported locales and contain English for every key.

English (`en`) is the mandatory default and fallback locale:
- `en` must be present in every catalog and every message.
- The build always includes `en`.
- A missing translation in another included locale resolves to English.
- A missing English value is a build error; runtime must not silently display source text as a fallback.

Placeholders use named braces, for example `{count}`. All translations of a message must use the same placeholder set.

## Build-time generation

`tools/localization/build_catalogs.py` validates catalog structure, namespace ownership, locale declarations, duplicate keys and duplicate legacy source aliases across catalogs, English completeness, NUL-free strings and placeholder consistency. Every selected locale must be declared by each supplied catalog; a catalog may omit an individual translation, in which case that message uses English. It generates deterministic C++/PROGMEM and JavaScript resources for an explicitly selected locale set. Firmware staging runs this generator against the CT catalog and any selected APPLICATION catalog before compiling; generated files are placed in the staged sketch, not copied back into source.

The tool is intentionally build-time only. Firmware does not parse JSON and does not load catalogs dynamically from the network or filesystem.

The initial generator is a foundation. Wiring generated resources into the firmware, replacing the legacy CT phrase dictionary, migrating all CT UI strings and migrating APPLICATION UI are separate implementation steps and must be validated before being considered complete.

## Resource and compatibility rules

- Select locales through the `localization_locales` input of the CT platform, release and integration workflows; `en` is always included. The default remains `en,uk,ru`. The generator rejects locale codes not declared by every supplied catalog. For local builds, run the generator with `--locales en,uk` (or another declared list) and direct both outputs into the staged sketch before compiling.
- Do not include catalogs of applications that are not part of the firmware composition.
- Do not add runtime heap-backed translation maps, JSON parsers, polling tasks or additional language persistence.
- Preserve the existing CT-owned language preference and NVS behavior during migration.
- Browser translation and C++-rendered UI must resolve through the same generated catalog.
- Unknown keys are a development/validation defect. They must be found by tests or build checks, not silently accepted as complete translations.

## Migration sequence

1. Establish catalog schema, generator and CI validation.
2. Migrate CT's current English/Ukrainian/Russian UI strings to stable keys and generated resources; preserve the current language selector and stored locale.
3. Expose a narrow CT public API for C++ and browser localization, including APPLICATION catalog composition.
4. Migrate ScalePrinter as the first APPLICATION consumer and add application-owned catalog validation to its two-target integration CI.
5. Add regression checks that detect newly introduced untranslated UI strings and verify standalone CT excludes APPLICATION resources.

No step changes the CT / APPLICATION ownership boundary.

## Runtime API (initial CT implementation)

The generated `ct_localization_generated.h` is consumed by `ct_localization.h`. The public inline API provides locale availability, locale enumeration, stable-key lookup. The browser-only `commonTranslate(source)` compatibility function uses source aliases retained in the generated JavaScript; the C++ table stores only stable keys and translated values to avoid duplicating legacy source phrases. It returns immutable flash-resident strings and uses a sorted catalog with binary search for stable-key lookup; it allocates no heap memory and creates no background task.

The shared browser resource is generated from the same catalog and served by CT as `/common-localization.js` before the existing COMMON UI behavior script. The legacy `commonTranslate(source)` entry point remains available during the staged migration and preserves exact/substring translation behavior for existing pages. Source phrases are transitional aliases only; new UI code should use stable namespaced keys. The `ct.legacy.k_*` keys are deterministic migration identifiers for the old phrase dictionary and should be replaced with descriptive keys as individual UI sections are migrated.

The initial firmware catalog contains 151 entries: 146 `ct.legacy.*` compatibility aliases migrated from existing COMMON phrases, three existing language-name labels, and two navigation labels. Only two descriptive keys are currently used by C++-rendered CT navigation; most CT UI remains on transitional phrase aliases or hardcoded language-specific strings and still requires migration. The existing NVS language preference and current three-language selector remain CT-owned. APPLICATION catalog aggregation is supported by the generator but still needs integration into each APPLICATION build pipeline before app-owned resources are available in a combined firmware.


## Current PR #31 verification record

- Main baseline at audit start: `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`.
- Localization branch before audit fixes: `9f72e2c0bef07481a7b0e68dd7fbce046a3e915a`; branch: `feat/localization-foundation`; PR: [#31](https://github.com/igor365days/CT/pull/31).
- Initial exact-head CI passed: platform run [50234488297](https://github.com/igor365days/CT/actions/runs/50234488297), localization run [50234488294](https://github.com/igor365days/CT/actions/runs/50234488294), release dry-run [50234488266](https://github.com/igor365days/CT/actions/runs/50234488266), integration [50234488263](https://github.com/igor365days/CT/actions/runs/50234488263). These runs predate the subsequent audit fixes.
- Platform CI built standalone CT on both targets with Arduino ESP32 core 3.3.12 and `min_spiffs` partition. Compile output was 1,245,597 bytes Flash / 40,368 bytes global RAM for ESP32-C3 and 1,158,080 bytes Flash / 49,952 bytes global RAM for Classic ESP32. These are build-time values, not runtime Heap/stack measurements.
- Integration CI compiled CT + ScalePrinter on both targets. The current ScalePrinter source has no localization catalog/UI migration, so this is composition/build validation only.
- The catalog currently contains 151 entries (146 transitional aliases and 5 descriptive keys). C++ page rendering uses the new stable lookup for two navigation labels; the remaining UI is not yet migrated. Browser-side `commonTranslate(source)` remains a compatibility alias layer.
- Native tests initially covered schema validity, mandatory English, placeholder consistency, duplicate keys/namespaces and message-level English fallback. Runtime C++ lookup behavior is not independently covered by a native test in this stage.
- An attempted baseline comparison was invalid: a workflow run initially treated as a main baseline checked out `refs/remotes/pull/31/merge`, not the exact main SHA. Therefore no reliable before/after Flash or Static RAM delta is established yet. A controlled baseline build against the exact main commit with the same target, core, FQBN, partition and build profile is still required.
- Runtime Heap, minimum free Heap, largest block, stack high-water and CPU measurements have not been collected for this localization commit. Do not infer them from compile metrics.
