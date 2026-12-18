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

### Validated source revision

- Repository: `igor365days/CT`.
- Main baseline: `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`.
- PR [#31](https://github.com/igor365days/CT/pull/31), branch `feat/localization-foundation`.
- Fully validated source HEAD: `4304b41fb5cd1b14ab1eec250ddc74479d555337`.
- PR #31 remains open, mergeable and unmerged. PR [#30](https://github.com/igor365days/CT/pull/30) remains open and untouched.

### Exact-head CI

All five workflows below completed successfully on `4304b41fb5cd1b14ab1eec250ddc74479d555337`:

| Workflow | Run | Result |
|---|---:|---|
| CT localization validation | [50258066287](https://github.com/igor365days/CT/actions/runs/50258066287) | PASS |
| CT localization baseline resource audit | [50258066125](https://github.com/igor365days/CT/actions/runs/50258066125) | PASS |
| CT + ScalePrinter integration | [50258066148](https://github.com/igor365days/CT/actions/runs/50258066148) | PASS |
| CT platform validation and delivery | [50258066310](https://github.com/igor365days/CT/actions/runs/50258066310) | PASS |
| CT release dry-run | [50258066106](https://github.com/igor365days/CT/actions/runs/50258066106) | PASS |

Validation details:
- 13 catalog/generator native tests passed.
- Production C++ runtime API functions were extracted verbatim from the firmware translation unit and compiled/executed with a host PROGMEM shim. The separate APPLICATION consumer translation unit linked and called the public API.
- The generated browser localization resource was executed in Node's VM for `en`, `uk` and `ru`; all 151 browser messages, legacy exact lookup, substring compatibility, fallback, unknown keys and locale switching passed.
- Static firmware wiring checks passed for localization resource route registration, script load order, selected-locale assignment, selector submission and NVS save handler.
- Standalone CT compiled for ESP32-C3 and Classic ESP32. CT + ScalePrinter integration compiled for both targets.
- Standalone delivery archive, manifest, checksums and verification report were generated and verified.
- Release dry-run completed successfully. Stable release publication was skipped as expected; no stable release was created.

### Catalog and API state

The UTF-8 JSON catalog contains 151 messages:
- 146 `ct.legacy.*` compatibility aliases;
- three language-name keys;
- two descriptive navigation keys.

The generated resources intentionally have different roles:
- C++ PROGMEM lookup table contains only five stable descriptive keys.
- Browser JavaScript resource contains all 151 messages and the 146 legacy source aliases.
- Legacy aliases are not duplicated in the C++ lookup table.
- Runtime JSON parsing is not used.

C++ API behavior verified:
- `commonLocalizationHasLocale(nullptr)` returns false.
- `commonLocalizationLocaleIndex(nullptr)` and unknown locales resolve to index 0 (English).
- `commonLocalizationCurrentLocale()` returns a pointer to immutable catalog storage; it remains valid across locale changes.
- `commonLocalizationLanguageAt()` returns nullptr for an out-of-range index.
- A null translation key returns an empty string.
- Unknown keys return the input key; unknown locales use English fallback.
- Binary search was tested for every C++ catalog key and all three locales.
- A separate APPLICATION translation unit linked and called all public API functions.
- Source inspection shows no heap allocation or string copy in the lookup path. This is not a runtime heap measurement.

Browser API behavior verified:
- `commonTranslateKey`, `commonTranslateSource` and compatibility alias `commonTranslate` execute correctly against the generated resource.
- Exact legacy lookup, substring replacement, unknown-key pass-through, locale fallback and changing `CT_UI_LANGUAGE` are covered.
- Source checks confirm that `/common-localization.js` is registered and loaded before `/common-ui.js`; the selected locale is assigned before catalog execution; the language selector submits to the CT-owned save handler.
- The existing COMMON DOM translation and MutationObserver hooks remain present.
- A real browser session against a running physical controller was not available. DOM rendering, actual HTTP response behavior and selector interaction on hardware remain physical/browser smoke-test items.

### Resource comparison

Baseline and candidate use Arduino ESP32 core 3.3.12, `min_spiffs`, matching FQBNs and comparable build identities.

| Target | Main Flash | Validated PR Flash | Delta | Main static RAM | PR static RAM |
|---|---:|---:|---:|---:|---:|
| ESP32-C3 | 1,217,981 B | 1,221,843 B | +3,862 B (+0.32%) | 40,368 B | 40,368 B |
| Classic ESP32 | 1,132,068 B | 1,135,644 B | +3,576 B (+0.32%) | 49,952 B | 49,952 B |

Before excluding legacy aliases from the C++ table, the Flash deltas were +27,608 B on ESP32-C3 and +26,012 B on Classic ESP32. The change reduced those increases by 23,746 B and 22,436 B respectively (approximately 86%). Static RAM did not change.

These are build metrics only. Runtime Heap, minimum free Heap, largest free block, stack high-water and CPU have not been measured.

### Remaining scope

- The localization foundation is validated at source/CI level.
- Most CT page text still relies on legacy browser source aliases or hardcoded text. Full CT UI migration to descriptive stable keys remains outstanding.
- The legacy `commonTranslate(source)` compatibility API must remain until every current caller is migrated.
- ScalePrinter's own catalog and UI have not been migrated. Integration compilation is not evidence of ScalePrinter localization.
- Standalone CT remains free of APPLICATION catalogs and sources.
- No PR merge, PR close or stable release operation has been performed.
- Next implementation stage: migrate CT UI by page groups, beginning with common navigation, headings and language selector; then dashboard, network/Wi-Fi, diagnostics, device identity, security, maintenance/OTA and dynamic messages. Remove legacy aliases only after their final callers are migrated.
