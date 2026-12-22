# CT localization implementation

Status: implementation candidate for the CT platform. This checkpoint and `docs/APPLICATION_LOCALIZATION.md` are the current references. Older dated implementation notes are historical snapshots and must not be used as the current branch or catalog state.

## Ownership and scope

- CT owns locale selection, the active locale, persistence, supported locale enumeration, localization runtime, generated resource serving, and build-time catalog composition.
- CT owns only `ct.*` messages. Each APPLICATION owns its own namespaced catalog and application-specific text.
- The same CT-selected locale is used by COMMON and the selected APPLICATION. An APPLICATION must not create another selector, NVS key, locale variable, or translation runtime.
- Standalone CT builds contain only the CT catalog. A combined build contains the CT catalog and only the selected APPLICATION catalog.
- Current firmware composition supports one selected APPLICATION. Localization does not introduce multi-APPLICATION dispatch.

## Current implementation inventory

The candidate catalog contains **509 messages**: **363 stable CT keys** and **146 compatibility aliases** retained for the legacy browser phrase translator. Supported locales are `en`, `uk`, and `ru`. English is mandatory, default, and per-message fallback.

The generated C++ PROGMEM table contains stable keys only. Legacy aliases remain browser-side and are not duplicated in the C++ table. The generated JavaScript resource provides stable-key lookup and the temporary legacy source-phrase compatibility API.

Implemented components:

- Existing CT-owned language selector and NVS persistence.
- Public C++ API in `projects/ct_transition_v0_1/ct_localization.h`.
- Generated C++/PROGMEM and browser JavaScript resources.
- Browser resource endpoint `/common-localization.js`.
- Active browser locale `window.CT_UI_LANGUAGE`.
- Stable-key lookup through `commonLocalizationTranslate(key)` and `commonTranslateKey(key)`.
- English fallback for missing non-English message values.
- Unknown-key behavior returns the key unchanged so missing coverage is detectable.
- Deterministic build-time catalog validation and generation in `tools/localization/build_catalogs.py`.
- No runtime JSON parsing, heap-backed translation map, extra task, timer, or network catalog loading.

Public C++ functions:

```cpp
bool commonLocalizationHasLocale(const char* locale);
size_t commonLocalizationLocaleIndex(const char* locale);
const char* commonLocalizationCurrentLocale();
const char* commonLocalizationLanguageAt(size_t index);
const char* commonLocalizationTranslate(const char* key, const char* locale);
const char* commonLocalizationTranslate(const char* key);
```

Browser API:

```javascript
window.commonTranslateKey("scaleprinter.page.title");
```

The generated browser resource must load before APPLICATION scripts that call the API. CT supplies the locale; APPLICATION only requests translations. C++ lookup returns immutable catalog pointers. The APIs return templates unchanged; placeholder substitution and output-context escaping remain the APPLICATION's responsibility, as specified in `docs/APPLICATION_LOCALIZATION.md`.

## Build contract

The generator accepts multiple catalogs and an explicit locale set. Every supplied catalog must declare all selected locales and provide a non-empty English value for every key. A missing non-English message value falls back to English.

The CT platform and release workflows generate standalone firmware from `localization/ct.json` only. The CT + APPLICATION integration workflow stages the CT sketch and selected APPLICATION sources, then generates one combined catalog from the CT catalog and that APPLICATION's catalog. Generated files are written only into the temporary staged sketch.

The generator validates namespaces, stable key syntax, duplicate keys/namespaces, duplicate legacy aliases, locale declarations, English completeness, NUL-free strings, and placeholder parity. The integration workflow records resolved CT and APPLICATION revisions and compiles ESP32-C3 and Classic ESP32. Standalone CT remains independent of APPLICATION repositories.

## Automated verification

The implementation candidate exact head `9afac11d81dfc1d99a1f32fffd60fcbbf708ca67` passed:

- localization validation #159;
- standalone CT/native/delivery #266, including ESP32-C3 and Classic ESP32;
- CT + ScalePrinter integration #259, both targets;
- main-baseline resource audit #114, both targets;
- release dry-run #180; stable publication skipped.

The implementation is being consolidated into a clean branch based on current main. That consolidation adds an explicit CT + sample APPLICATION catalog composition test and ensures catalog validation runs in the regular platform and release native-test suites. Fresh CI on the clean branch is required.

These CI results prove automated checks and compilation only. They do not prove OTA installation, browser interaction, locale persistence on hardware, or expired-session recovery.

## Physical acceptance required before APPLICATION dependency approval

Use the exact OTA package produced by CI for the candidate commit, with the matching OTA image for each board. These are OTA application images, not full-flash/merged images.

For **ESP32-C3** and **Classic ESP32**, separately verify:

1. Install the matching localization-enabled firmware through the existing CT OTA page. Confirm normal operation and that build identity matches the tested candidate.
2. Switch through `en`, `uk`, and `ru`. Confirm the language is applied to COMMON navigation, pages, forms, validation/error feedback, status, maintenance, connections, and OTA UI.
3. Restart and power-cycle while each language is selected. Confirm the selected locale remains active after boot and in a new browser session.
4. Open a page, allow the web session to expire, then submit the language form from the stale page. Confirm the request goes through authentication, successful login lands on the safe controller page rather than a POST-only URL/404, and the user can repeat the language change.
5. Confirm unsupported locale input resolves to English and normal CT services remain operational.

Record board, source SHA/build identity, OTA result, selected locale, reboot/persistence result, stale-session result, and any error. Do not mark physical checks passed without device evidence.

## Dependency gate for APPLICATION

An APPLICATION may use this implementation only after:

- the clean CT implementation PR is reviewed and merged into `main`;
- fresh CI passes on the exact PR head and resulting main commit;
- physical acceptance above is recorded for both supported boards;
- the exact merged CT SHA is supplied to the APPLICATION repository and pinned in its integration workflow.

The normative application-side sequence, catalog schema, stable-key rules, C++/browser usage, placeholder handling, safe output rules, and test requirements are in `docs/APPLICATION_LOCALIZATION.md`.

No stable CT release is implied. Stable release remains governed by `docs/RELEASING.md`.
