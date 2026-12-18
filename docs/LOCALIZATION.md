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
- PR: [#31](https://github.com/igor365days/CT/pull/31), branch `feat/localization-foundation`; latest audit commit: `db8e2571e22fef62fe8fd31ade54b89d7a55f113`. The PR remains open and has not been merged.
- Current CI on the audit commit:
  - Platform validation [run 50254607678](https://github.com/igor365days/CT/actions/runs/50254607678): native tests, standalone ESP32-C3 and Classic ESP32 builds, and standalone delivery assembly passed.
  - Localization validation [run 50254607698](https://github.com/igor365days/CT/actions/runs/50254607698): 12 catalog/generator tests and generated-resource reproducibility checks passed.
  - CT + ScalePrinter integration [run 50254607707](https://github.com/igor365days/CT/actions/runs/50254607707): both target builds passed. This verifies composition/compilation only; ScalePrinter UI has not migrated to the localization API.
  - Exact-main resource baseline [run 50254607666](https://github.com/igor365days/CT/actions/runs/50254607666): both target builds passed against the PR base SHA using the same Arduino ESP32 core 3.3.12, FQBN, `min_spiffs` partition, compiler flags and equivalent-width build identity metadata.
  - Release dry-run [run 50254607663](https://github.com/igor365days/CT/actions/runs/50254607663): still running at the time this record was updated; refresh before treating the release workflow as complete.
- Controlled build-size comparison (main SHA above versus PR firmware source at audit commit; Arduino ESP32 core 3.3.12; `min_spiffs`; identical FQBN and warnings profile):

  | Target | Main Flash | PR Flash | Delta | Main static RAM | PR static RAM |
  |---|---:|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,981 B | 1,245,589 B | +27,608 B (+2.27%) | 40,368 B | 40,368 B |
  | Classic ESP32 | 1,132,068 B | 1,158,080 B | +26,012 B (+2.30%) | 49,952 B | 49,952 B |

  These are compiler-reported Flash and global/static RAM figures. The baseline and PR compile used the same target profile; the audit workflow normalizes the build-run identity field to the same width. Static RAM is unchanged. The Flash increase is the cost of the catalog/runtime localization foundation and is not a runtime Heap measurement.
- Runtime Heap, minimum free Heap, largest free block, task stack high-water and CPU measurements have not been collected for this localization change. Do not infer them from compile metrics.
- Catalog contains 151 entries: 146 `ct.legacy.*` compatibility aliases, three language-name labels and two descriptive navigation labels. Only the two navigation labels are currently wired into C++-rendered CT UI. Most CT UI remains on transitional phrase aliases or hardcoded strings and still requires staged migration.
- C++ API is exposed through `ct_localization.h`; lookup uses binary search over a sorted PROGMEM catalog. Unknown keys return the key; unknown locales resolve to English. The browser resource is generated from the same catalog and retains `commonTranslate(source)` as a compatibility entry point. Runtime C++ lookup itself is not independently exercised by native tests in this foundation stage.
- Audit fixes added strict requested-locale validation, mandatory unique `en`, catalog-declared locale checks, NUL rejection, duplicate source-alias rejection, restored negative tests and corrected the `ct.navigation.language` alias collision. Generated C++/JS resources are regenerated from the catalog and CI verifies byte-for-byte reproducibility. The `en,uk` reduced build is also checked to exclude Russian translation fields.
- PR [#30](https://github.com/igor365days/CT/pull/30) is the earlier catalog/generator-only implementation. Its essential generator/catalog functionality is subsumed by #31; its additional negative validation cases have been restored in #31. No unique feature requiring a separate merge was identified. Do not merge or close #30 without explicit approval.
- Migration remains incomplete: shared header/navigation, home/dashboard, network/Wi-Fi, status/diagnostics, identity, security/authentication, OTA/maintenance/error pages, browser dynamic messages and ScalePrinter must be migrated in subsequent steps. Keep the compatibility alias until all current usages have moved to stable keys.
- No PR merge, PR close or stable release operation has been performed.
