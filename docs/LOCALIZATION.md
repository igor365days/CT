# CT / APPLICATION localization architecture

Status: active staged migration of CT-owned browser and firmware UI. The current implementation uses generated catalog resources and the public CT runtime API. The UI migration is not complete.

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

## Runtime API and compatibility

The generated `ct_localization_generated.h` is consumed by `ct_localization.h`. The public inline API provides locale availability, locale enumeration and stable-key lookup. The C++ table stores descriptive stable keys and translated values in flash; lookup uses binary search and does not allocate heap memory or create a background task.

The generated browser resource is served by CT as `/common-localization.js` before the existing COMMON UI behavior script. It exposes stable-key lookup as `commonTranslateKey(key)` and retains `commonTranslate(source)` as a compatibility entry point backed by source aliases. The aliases remain only for unmigrated legacy UI. New UI code must use stable namespaced keys. Do not remove `commonTranslate(source)` while any legacy caller remains.

## Current catalog and coverage

The CT catalog contains **282 messages**:
- 146 `ct.legacy.*` compatibility aliases.
- 136 descriptive stable keys.

Generated resources:
- C++ PROGMEM contains the 136 stable keys only.
- Browser JavaScript contains all 282 messages, including legacy source aliases.
- Legacy source aliases are not duplicated in the C++ table.
- Runtime JSON parsing, heap-backed translation maps and background localization tasks are not used.

Stable-key migration covers:
- shared navigation, language selector and dashboard;
- all 39 CT page headers;
- network overview and connection state;
- Wi-Fi setup form, IP/DNS settings and port forwarding;
- Wi-Fi profile listing, selection, editing and connection flow;
- Wi-Fi network scan and interrupted browser request feedback; server-side profile validation, storage, duplicate/invalid input, network connection, successful save, and NVS persistence feedback.

The current network feedback additions are:
- `ct.wifi.feedback.scan_in_progress`
- `ct.wifi.feedback.connection_interrupted`
- `ct.wifi.feedback.storage_unavailable`
- `ct.wifi.feedback.profile_index_invalid`
- `ct.wifi.feedback.profile_ssid_required`
- `ct.wifi.feedback.profile_duplicate`
- `ct.wifi.feedback.profile_save_failed`
- `ct.wifi.feedback.config_save_failed`
- `ct.wifi.feedback.profile_order_save_failed`
- `ct.wifi.feedback.selected_config_save_failed`
- `ct.wifi.feedback.ssid_required`
- `ct.wifi.feedback.save_success`
- `ct.wifi.feedback.connection_failed`
- `ct.wifi.feedback.profile_persistence_failed`
- `ct.wifi.feedback.config_persistence_failed`
- `ct.wifi.feedback.retry_profile_save`
- `ct.wifi.feedback.profile_commit_failed`

Remaining CT UI work includes diagnostics, device identity, security and authorization, maintenance/OTA, reset/restart, and other dynamic messages still written as literal strings or legacy calls. The catalog should be extended by coherent functional groups; this is not a reason to delay hardware validation of the already built localization candidate.

ScalePrinter's own catalog and UI are a separate APPLICATION task and have not been migrated in the CT repository.

## Locale selection and resource discipline

- Select locales through the `localization_locales` input of CT platform, release and integration workflows; `en` is always included. The default remains `en,uk,ru`.
- Do not include catalogs of applications that are not part of the firmware composition.
- Do not add runtime heap-backed translation maps, JSON parsers, polling tasks or additional language persistence.
- Preserve the existing CT-owned language preference and NVS behavior.
- Browser translation and C++-rendered UI must resolve through the same generated catalog.
- Unknown keys are a development/validation defect; they must be detected by tests or build checks.

## Verification and current candidate

### Source revisions

- Main baseline: `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`.
- Localization foundation: PR [#31](https://github.com/igor365days/CT/pull/31), source `8618cb2b65d64c43ec6cb05ec593909eafadb8c4`.
- Network feedback work: branch `feat/network-feedback-localization`, based on PR #31 head. Use GitHub for the current exact branch HEAD.

### PR #31 exact-head checks on 8618cb2

All five workflows passed:
- Localization validation [run 50265851169](https://github.com/igor365days/CT/actions/runs/50265851169).
- Baseline resource audit [run 50265851178](https://github.com/igor365days/CT/actions/runs/50265851178).
- CT + ScalePrinter integration [run 50265851275](https://github.com/igor365days/CT/actions/runs/50265851275), both targets.
- Platform validation and delivery [run 50265851155](https://github.com/igor365days/CT/actions/runs/50265851155), both targets.
- Release dry-run [run 50265851245](https://github.com/igor365days/CT/actions/runs/50265851245), successful. Native tests, both standalone target builds and complete package verification passed; immutable publication was skipped because this was a dry-run.

The CI results verify compilation and automated tests, not physical browser/controller behavior.

### Resource baseline

Arduino ESP32 core 3.3.12, `min_spiffs`, matching FQBNs and build identities:

| Target | Main Flash | Candidate Flash | Delta | Main static RAM | Candidate static RAM |
|---|---:|---:|---:|---:|---:|
| ESP32-C3 | 1,217,981 B | 1,252,733 B | +34,752 B (+2.85%) | 40,368 B | 40,368 B |
| Classic ESP32 | 1,132,068 B | 1,165,280 B | +33,212 B (+2.93%) | 49,952 B | 49,952 B |

These are build metrics only. Runtime Heap, minimum free Heap, largest free block, stack high-water and CPU have not been measured.

The standalone firmware package for source `8618cb2` is available from [release dry-run artifact 17211804329](https://github.com/igor365days/CT/actions/runs/50265851245/artifacts/17211804329). It contains both supported target binaries, manifests and checksums. Physical OTA validation remains outstanding.

## Migration sequence

1. Complete network-save success/error messages and their regression checks.
2. Migrate diagnostics and controller identity.
3. Migrate security and authorization.
4. Migrate maintenance, OTA, reset and restart.
5. Search all CT sources for remaining literal UI strings and legacy translator calls.
6. Remove legacy aliases only after confirming there are no callers or installed compatibility consumers.
7. Verify English, Ukrainian and Russian and both full and reduced locale build sets.
8. Keep APPLICATION-owned catalogs in their application repositories.
