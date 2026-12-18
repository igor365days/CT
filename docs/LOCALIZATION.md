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

- Main baseline: `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`.
- PR [#31](https://github.com/igor365days/CT/pull/31), branch `feat/localization-foundation`; current HEAD at this record: `7b4fcedde0afcc517ce198a3bbc4910581e6c0e1`. PR remains open and unmerged.
- Exact-head CI on `7b4fcedde0afcc517ce198a3bbc4910581e6c0e1` completed successfully:
  - Localization validation [run 50255265140](https://github.com/igor365days/CT/actions/runs/50255265140): passed.
  - Baseline resource audit [run 50255265063](https://github.com/igor365days/CT/actions/runs/50255265063): passed.
  - CT + ScalePrinter integration [run 50255265030](https://github.com/igor365days/CT/actions/runs/50255265030): passed both target builds; this verifies composition/compilation only, not ScalePrinter UI localization.
  - CT platform validation and delivery [run 50255265050](https://github.com/igor365days/CT/actions/runs/50255265050): passed.
  - CT release dry-run [run 50255265099](https://github.com/igor365days/CT/actions/runs/50255265099): completed successfully; native tests, ESP32-C3 and Classic ESP32 builds, and package generation/verification passed. Stable release publication was skipped as expected for dry-run.
- Controlled build-size comparison against exact main baseline, Arduino ESP32 core 3.3.12, `min_spiffs`, same FQBN and comparable build identity:
  
  | Target | Main Flash | PR Flash | Delta | Main static RAM | PR static RAM |
  |---|---:|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,981 B | 1,245,589 B | +27,608 B (+2.27%) | 40,368 B | 40,368 B |
  | Classic ESP32 | 1,132,068 B | 1,158,080 B | +26,012 B (+2.30%) | 49,952 B | 49,952 B |

  These are compiler-reported build metrics. Static RAM is unchanged; Flash increases by approximately 2.3%. They are not runtime Heap, stack or CPU measurements.
- Runtime Heap, minimum free Heap, largest free block, task stack high-water and CPU measurements specifically attributable to this localization change have not been collected.
- Catalog remains 151 entries: 146 `ct.legacy.*` compatibility aliases, three language-name labels and two descriptive navigation labels. Only the two navigation labels are currently used by C++-rendered CT navigation. Most CT UI remains on legacy aliases or hardcoded text; ScalePrinter has not migrated.
- C++ API source review at this HEAD:
  - `commonLocalizationHasLocale(nullptr)` returns false.
  - `commonLocalizationLocaleIndex(nullptr)` and unknown locales return index 0 (mandatory English).
  - `commonLocalizationLanguageAt()` returns nullptr for an out-of-range index.
  - `commonLocalizationTranslate(nullptr, ...)` returns an empty string; unknown keys return the input key.
  - The binary search reads key/value pointers through `pgm_read_ptr`; the returned values point into immutable generated catalog storage. The implementation performs no heap allocation or string copy in lookup.
  - This is source-level inspection only. A dedicated native test of the actual production C++ runtime functions is still outstanding; do not treat generator tests or firmware compilation as such a test.
- Browser API source review at this HEAD:
  - CT serves `/common-localization.js?lang=...` before `/common-ui.js?lang=...`.
  - The localization response validates the requested locale against the generated locale list and sets `window.CT_UI_LANGUAGE` before the generated catalog code executes.
  - The generated resource exposes `window.commonTranslateKey`, `window.commonTranslateSource` and the compatibility alias `window.commonTranslate`.
  - The shared UI script calls the compatibility function; the language selector posts to the CT-owned save handler, which validates and persists the locale before redirecting.
  - This is static source-path inspection, not an execution in a real browser or on a physical controller. Browser behavior, dynamic DOM updates and interaction with all existing COMMON scripts remain to be exercised.
- The generator's 12 native tests and exact generated-resource reproducibility checks passed in localization run 50255265140. There are not yet independent native runtime API tests or automated browser integration tests.
- PR [#30](https://github.com/igor365days/CT/pull/30) remains open and untouched. Its generator/catalog functionality is subsumed by #31; do not merge or close it without explicit approval.
- No PR merge, PR close or stable release operation has been performed.
