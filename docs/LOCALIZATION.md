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


## Current PR #31 implementation and verification

### Current source revision

- Repository: `igor365days/CT`.
- Main baseline: `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`.
- PR [#31](https://github.com/igor365days/CT/pull/31), branch `feat/localization-foundation`.
- Verified firmware source revision: `9a91ccb0c4929acf0ca47188b88af28f276e50a5`.
- PR #31 remains open, mergeable and unmerged. PR #30 remains open and untouched.

### Exact-head CI

All five workflows completed successfully on the firmware source revision:

| Workflow | Run | Result |
|---|---:|---|
| CT localization validation | [50265018948](https://github.com/igor365days/CT/actions/runs/50265018948) | PASS |
| CT localization baseline resource audit | [50265019011](https://github.com/igor365days/CT/actions/runs/50265019011) | PASS |
| CT + ScalePrinter integration | [50265019046](https://github.com/igor365days/CT/actions/runs/50265019046) | PASS |
| CT platform validation and delivery | [50265019062](https://github.com/igor365days/CT/actions/runs/50265019062) | PASS |
| CT release dry-run | [50265018959](https://github.com/igor365days/CT/actions/runs/50265018959) | PASS |

Validation details:

- All 13 native catalog/generator tests passed.
- Production C++ localization API was compiled and executed in the host test harness; a separate APPLICATION translation unit linked against and called the public API.
- Generated browser API was executed in Node VM for all 265 catalog messages in `en`, `uk` and `ru`; stable-key lookup, legacy exact/substring compatibility, fallback, unknown keys and locale switching passed.
- Static checks cover dashboard stable keys, all 39 page-header calls, network/Wi-Fi stable-key migration and browser resource wiring.
- Standalone CT compiled for ESP32-C3 and Classic ESP32.
- CT + ScalePrinter integration compiled for both targets.
- Standalone delivery archive, manifest and checksums were assembled and verified.
- Release dry-run passed. Stable publication was skipped as expected; no stable release was created.
- Browser interaction and physical controller behavior have not yet been tested.

### Catalog and runtime resource split

The UTF-8 JSON catalog contains **265 messages**:

- 146 `ct.legacy.*` browser compatibility aliases.
- 119 descriptive stable keys.

Generated resources:

- C++ PROGMEM lookup table: 119 stable keys only.
- Browser JavaScript resource: all 265 messages, including the 146 legacy aliases.
- Legacy aliases are not duplicated in the C++ table.
- Runtime JSON parsing, heap-backed translation maps and background localization tasks are not used.

The existing CT-owned locale preference, NVS persistence, English default/fallback and three-language selector remain in place. New UI code uses stable namespaced keys. The `commonTranslate(source)` compatibility entry point remains until all legacy callers are migrated.

### Resource comparison

Baseline and candidate use Arduino ESP32 core 3.3.12, `min_spiffs`, matching FQBNs and comparable build identities.

| Target | Main Flash | Candidate Flash | Delta | Main static RAM | Candidate static RAM |
|---|---:|---:|---:|---:|---:|
| ESP32-C3 | 1,217,981 B | 1,252,733 B | +34,752 B (+2.85%) | 40,368 B | 40,368 B |
| Classic ESP32 | 1,132,068 B | 1,165,280 B | +33,212 B (+2.93%) | 49,952 B | 49,952 B |

Static RAM is unchanged. The Flash increase reflects the expanded browser catalog embedded in the firmware. These are build metrics only. Runtime Heap, minimum free Heap, largest free block, stack high-water and CPU have not been measured.

### Current migration coverage and remaining scope

Stable-key migration now covers:

- shared navigation, language selector and dashboard cards;
- all 39 CT page headers;
- network overview and connection state;
- Wi-Fi setup form, IP/DNS settings and port-forwarding controls;
- Wi-Fi profile list, selection, editing and connection confirmation.

The CT UI migration is still incremental. Remaining work includes network-save success/error responses, diagnostics, device identity, security, maintenance/OTA and other dynamic messages. Existing legacy translation remains active for unmigrated strings. ScalePrinter's own catalog and UI are a separate APPLICATION task and have not been migrated.

### Test package

The verified standalone delivery package for source revision `9a91ccb` is available from [CI artifact 17213160436](https://github.com/igor365days/CT/actions/runs/50265019062/artifacts/17213160436). It contains the ESP32-C3 and Classic ESP32 firmware binaries and `SHA256SUMS.txt`.

No PR merge, PR close or stable release operation has been performed.
