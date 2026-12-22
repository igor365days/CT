# APPLICATION localization standard

Status: normative developer guide. The CT localization runtime and generator are being consolidated through the CT platform-completion candidate. Do not change an APPLICATION production CT pin until the implementation is merged into CT main, exact-head CI is green, and physical acceptance is recorded.

## 1. Purpose and ownership

This guide defines the common localization contract for every APPLICATION built on CT. Follow it for existing applications and new application repositories.

The ownership boundary is:

- **CT owns** the active interface locale, locale selection, persistence, available locales, the localization runtime/API, and composition of generated resources.
- **Each APPLICATION owns** its own translation catalog, stable keys, translations, and all application-specific user-facing text.
- CT's catalog contains only **ct.*** keys. An application catalog contains only that application's namespace (for example, **scaleprinter.***).
- APPLICATION must not create a second language selector, locale setting, NVS key, translation engine, or runtime catalog loader.
- Standalone CT contains only the CT catalog. A CT + APPLICATION firmware contains the CT catalog plus only the selected APPLICATION catalog.

The runtime composition remains one selected APPLICATION. This localization contract does not introduce a multi-application dispatcher.

## 2. CT dependency gate

The public localization API and generator must exist in the exact CT revision used by an APPLICATION build. Do not infer availability from a CT version label or a moving branch name.

The implementation source is being consolidated into the CT branch `feat/localization-platform-completion`, based on current CT main. The earlier implementation PR [#43](https://github.com/igor365days/CT/pull/43) and validation-only PR [#44](https://github.com/igor365days/CT/pull/44) are historical validation vehicles; PR #44 must never be merged. The clean implementation PR and its exact head SHA are recorded in `docs/STATUS.md` after creation.

The implementation candidate has passed the five automated workflow classes on its earlier exact head, but physical OTA, locale switching/persistence and expired-session recovery are still outstanding. The candidate is not yet an approved production dependency.

Therefore:

1. The current CT main does not yet contain the localization runtime/generator and must not be used as the localization-enabled dependency.
2. An APPLICATION may prepare its catalog and inventory independently, but must not change its production CT pin or claim runtime integration until the approved CT main revision contains the public header, runtime, browser resource handler and generator.
3. Pin the exact merged CT main commit SHA in integration CI and record the resolved SHA in the build manifest.
4. The application must use CT's active locale and public APIs. It must not create its own selector, locale persistence, NVS key, or translation runtime.
5. Recheck the live CT dependency gate before application integration; never use a moving branch name as the production pin.

## 3. Application catalog

Store the catalog in the APPLICATION repository:

~~~text
localization/
  scaleprinter.json
~~~

Use the application's canonical namespace and filename. For ScalePrinter, the namespace is **scaleprinter**; other applications use their own unique lowercase namespace.

Catalog schema version 1:

~~~json
{
  "schema_version": 1,
  "namespace": "scaleprinter",
  "locales": ["en", "uk", "ru"],
  "messages": {
    "scaleprinter.page.title": {
      "en": "Scale management",
      "uk": "Керування вагами",
      "ru": "Управление весами"
    },
    "scaleprinter.action.save": {
      "en": "Save",
      "uk": "Зберегти",
      "ru": "Сохранить"
    }
  }
}
~~~

Rules:

- UTF-8 JSON, schema_version 1.
- Every key must begin with the declared namespace and use lowercase dot-separated stable identifiers. Use names such as **scaleprinter.page.title**, **scaleprinter.profile.save**, **scaleprinter.error.profile_invalid**.
- Keys identify meaning, not current wording. Never use translated text, page position, or a source-language sentence as a new key.
- Every message must have a non-empty English (en) value. English is mandatory and is the default/fallback language.
- Declare every locale that may be selected in the firmware. The standard ecosystem set is en, uk, ru; a reduced firmware build may select a declared subset, always including en.
- A non-English translation may be omitted for an individual message; the generator then uses that message's English value. Do not omit the English value.
- Keep translations semantically equivalent and preserve all named placeholders exactly.
- Do not add CT-owned keys to an application catalog or application keys to CT's catalog.
- Do not add a source alias for new messages. Source aliases are a temporary compatibility facility for legacy CT browser text, not the APPLICATION key model.
- Duplicate keys across the CT and APPLICATION catalogs, duplicate namespaces, invalid keys, undeclared locales, empty values, NUL characters, and placeholder mismatches are validation errors.

## 4. Stable keys and message design

Create keys by UI domain and meaning, for example:

- **scaleprinter.page.*** — page titles and page-level descriptions;
- **scaleprinter.navigation.*** — application navigation;
- **scaleprinter.profile.*** — scale profile editor and profile list;
- **scaleprinter.weight.*** — weight display and reading actions;
- **scaleprinter.product.*** — product catalog and import;
- **scaleprinter.template.*** — label templates;
- **scaleprinter.print.*** — printing actions and outcomes;
- **scaleprinter.error.*** — user-facing errors.

Use separate keys when messages have different meanings or grammatical contexts, even if the English text is currently identical. Reuse one key only when the meaning and usage are genuinely identical. Do not rename a key merely because its translation wording is improved; stable keys decouple code from translator wording.

Keep protocol values, machine-readable API values, identifiers, units, and user data out of the catalog unless they are actually human-facing labels. Do not translate JSON property names, enum values, URLs, protocol frames, log tokens, or stored configuration values.

## 5. C++ APPLICATION API

Include the public CT header:

~~~cpp
#include "ct_localization.h"
~~~

Translate a stable key using the active CT locale:

~~~cpp
const char* title =
    commonLocalizationTranslate("scaleprinter.page.title");
~~~

The public API also exposes:

~~~cpp
commonLocalizationCurrentLocale();
commonLocalizationHasLocale("uk");
commonLocalizationLocaleIndex("uk");
commonLocalizationLanguageAt(0);
commonLocalizationTranslate("scaleprinter.page.title", "uk");
~~~

Use the one-argument commonLocalizationTranslate(key) for normal UI rendering. The explicit-locale overload is for deliberate locale-specific operations and tests, not for maintaining an APPLICATION language setting.

Contract:

- Returned translation pointers refer to immutable catalog storage; do not free or modify them.
- A null key returns an empty string.
- An unknown key returns the key unchanged. Treat this as a missing-catalog defect and catch it in tests; do not rely on this behavior as a user-facing fallback.
- An unsupported explicit locale resolves to English.
- APPLICATION does not set or persist the active locale.

The API returns a translated template string. It does not currently provide named-placeholder substitution or HTML escaping. If a message needs dynamic values, use an APPLICATION-owned, bounded formatting routine appropriate to that call site. Do not introduce unbounded dynamic strings or a general formatting framework without a measured need. Keep translated text and dynamic values separate until the correct output-escaping step.

For HTML output, escape translated text and every dynamic value for the output context. Prefer writing fixed HTML structure separately from text. Never concatenate untrusted values into HTML markup. For plain text, logs, or machine-readable responses, use the appropriate output encoding and preserve existing API contracts.

## 6. Browser JavaScript API

The CT-generated browser resource exposes:

~~~javascript
window.commonTranslateKey("scaleprinter.action.save")
~~~

The short form is available after the generated resource has executed:

~~~javascript
commonTranslateKey("scaleprinter.action.save")
~~~

CT serves the generated localization resource at **/common-localization.js**. Include it before any APPLICATION script that calls commonTranslateKey. The selected locale is supplied by CT as window.CT_UI_LANGUAGE; APPLICATION must not overwrite it or keep its own locale variable.

Example:

~~~javascript
const saveButton = document.getElementById("saveButton");
if (saveButton) {
  saveButton.textContent = commonTranslateKey("scaleprinter.action.save");
}
~~~

Use textContent, form value, or DOM text nodes for translated text. Do not place translated strings or interpolated user data into innerHTML. If a page requires markup, create the fixed elements separately and assign each text node safely.

The browser API returns the English fallback for a missing translation in a selected locale. An unknown key is returned unchanged and must be caught by validation/tests. Do not use the legacy commonTranslate(source) phrase translator for new APPLICATION code.

## 7. Dynamic values and placeholders

Use named placeholders in the catalog, for example:

~~~json
"scaleprinter.profile.count": {
  "en": "{count} profiles",
  "uk": "Профілів: {count}",
  "ru": "Профилей: {count}"
}
~~~

Every translation must contain exactly the same placeholder names as the English value. The generator checks this.

The current lookup APIs return the template unchanged; they do not replace {count}. Each APPLICATION must therefore perform substitution at the point of use using a bounded, tested helper or explicit bounded formatting. Requirements:

- Replace only known placeholder tokens; do not interpret arbitrary format strings from the catalog.
- Keep values typed until formatting and validate numeric/range constraints before display.
- Apply HTML escaping to each dynamic value when inserting into HTML. Translation lookup is not an escaping function.
- In browser code, assign the final text with textContent or a form value, never innerHTML.
- Do not use sprintf with catalog text as a format string. Do not allow a translation to control format specifiers.
- Add tests for missing, repeated, and unexpected placeholders, boundary values, and values containing HTML-significant characters.

If dynamic formatting becomes common across multiple APPLICATIONs, propose a separate CT API change with an explicit bounded-memory and escaping contract. Do not silently create competing formatting helpers in multiple applications and call them a CT standard.

## 8. Build-time catalog composition

Catalogs are source files, not runtime assets. The firmware build combines only the CT catalog and the selected APPLICATION catalog and generates C++ PROGMEM and browser-JavaScript resources in the temporary staged CT sketch.

The CT generator is:

~~~text
tools/localization/build_catalogs.py
~~~

Example staging invocation from the CT repository root:

~~~bash
python3 tools/localization/build_catalogs.py \
  --catalog localization/ct.json \
  --catalog ../ScalePrinter/localization/scaleprinter.json \
  --locales en,uk,ru \
  --output-cpp build-src/ct_transition_v0_1/ct_localization_generated.h \
  --output-js build-src/ct_transition_v0_1/ct_localization_generated.js
~~~

Adapt the APPLICATION path to the actual checkout layout. The generated files belong only in the staged build directory. Never commit generated combined catalogs into CT or APPLICATION source directories.

The APPLICATION integration workflow must:

1. Check out and record exact CT and APPLICATION commit SHAs.
2. Verify the selected CT revision contains the localization generator, public header/runtime and browser resource handler.
3. Stage CT and the selected APPLICATION as it already does for the existing integration build.
4. Run the generator with exactly two catalogs: CT's localization/ct.json and the selected APPLICATION's catalog.
5. Pass the selected locale list; en must always be included. Default ecosystem profile: en,uk,ru.
6. Fail on generator validation errors before firmware compilation.
7. Compile ESP32-C3 and Classic ESP32 using the toolchain and partition profile required by the pinned CT revision.
8. Record both source SHAs, locale set, target, toolchain, build results and artifact checksums in the build manifest.

Standalone CT builds must continue invoking the generator with only localization/ct.json. They must never include an APPLICATION catalog or require an APPLICATION repository.

For a local build, use the same generator and staging process. It must not require GitHub Actions, GitHub API access, credentials, or network access.

## 9. Locale selection and fallback

- CT is the only owner of the selected locale and its persistence.
- English (en) is mandatory, default, and fallback.
- The firmware build decides which declared locales are compiled in. Only selected locales are included in the generated firmware resources.
- The application catalog must declare every locale selected for the combined firmware, even if some individual messages use English fallback.
- APPLICATION must not display a second language selector or write a separate locale preference.
- An unavailable locale is a build/configuration issue. Do not invent a locale or silently use an unrelated translation.
- Changing locale through the CT selector must affect both CT and APPLICATION UI through the same runtime catalog.

## 10. Validation and completion criteria

A localization change is complete only when all applicable checks pass on the exact candidate commit:

### Catalog and generator

- Parse the catalog as UTF-8 JSON and validate schema, namespace, stable keys, English completeness, declared locales, non-empty strings, NUL absence, unique keys and placeholder parity.
- Run the CT generator with the CT and APPLICATION catalogs together.
- Verify deterministic generated output and exact parity with the committed generator result where generated artifacts are retained.
- Verify unknown application keys are detected by source/catalog tests.

### Source migration

- Inventory every user-visible string in C++, HTML, JavaScript, server responses, confirmations, validation errors, empty states, dynamic feedback and upload/print outcomes.
- Replace hardcoded UI strings with application-owned stable keys.
- Do not translate machine-readable JSON values, protocol tokens, logs intended for diagnostics, identifiers, or user-provided content.
- Ensure all application pages load the CT localization browser resource before application scripts.
- Check every output context for HTML/JavaScript escaping and safe DOM assignment.
- Preserve HTTP status codes, JSON contracts, routes, form names, storage formats, protocol behavior and existing application semantics.

### Automated tests and firmware

- Add native tests for catalog validation, placeholders, key coverage, fallback and formatting helpers.
- Add source-level regression checks for representative C++ and browser call sites and for newly introduced hardcoded user-facing strings.
- Run the application's full native test suite.
- Run the combined CT + APPLICATION integration workflow for ESP32-C3 and Classic ESP32 on the exact same source candidate and locale set.
- Inspect the manifest and verify exact CT/APPLICATION SHAs and artifact checksums.
- Compare Flash and Static RAM against a matching baseline when the change is material. Build metrics are not runtime heap/stack/CPU measurements.

### Physical validation

CI proves catalog validation, native tests and compilation only. It does not prove browser rendering or controller behavior. Perform physical locale-switching/persistence and representative UI checks on hardware when the localization-enabled CT/application candidate is first introduced, and repeat only when later changes affect those paths.

A migration is not complete while any user-visible application string remains hardcoded in a supported locale path, any key is missing, any placeholder is inconsistent, or any selected locale lacks its required catalog declaration.

## 11. Implementation sequence for an existing APPLICATION

1. Verify the live CT and APPLICATION repository heads, open PRs, current CT localization dependency and integration workflow.
2. Create an isolated APPLICATION branch. Do not change unrelated business logic or hardware behavior.
3. Add the application catalog with the agreed namespace and all required locale declarations.
4. Inventory UI strings by page, server handler and browser behavior; group by semantic domain.
5. Migrate one coherent UI area at a time to stable keys, including success/error/validation feedback.
6. Add tests for each migrated area before proceeding.
7. Integrate the catalog generator into the staged build without changing standalone CT behavior.
8. Validate both boards and all selected locales; inspect the generated resources and manifest.
9. Update the APPLICATION STATUS and developer handoff with the exact CT and APPLICATION SHAs, CI evidence, remaining coverage and physical-test status.
10. Keep the PR unmerged until explicitly approved by the repository owner.

## 12. Related contracts

- [CT localization architecture and runtime status](LOCALIZATION.md) — maintained in the CT repository when the localization foundation is integrated.
- [APPLICATION build integration](APPLICATION_BUILD_INTEGRATION.md) — source pinning, staging, metadata, CI and manifests.
- [CT public localization header](../projects/ct_transition_v0_1/ct_localization.h).
- [CT localization generator](../tools/localization/build_catalogs.py).
