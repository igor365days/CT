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
- PR [#31](https://github.com/igor365days/CT/pull/31), original foundation branch `feat/localization-foundation`.
- Last fully verified foundation commit: `8618cb2b65d64c43ec6cb05ec593909eafadb8c4`.
- Network save-result migration is being developed separately on `feat/network-save-localization`; do not treat its current commits as verified firmware.
- PR #31 remains open, mergeable and unmerged. PR #30 remains open and untouched.

### Exact-head CI for foundation commit 8618cb2

All five workflows have completed successfully on the exact foundation commit:

| Workflow | Run | Result |
|---|---:|---|
| CT localization validation | [50265851169](https://github.com/igor365days/CT/actions/runs/50265851169) | PASS |
| CT localization baseline resource audit | [50265851178](https://github.com/igor365days/CT/actions/runs/50265851178) | PASS |
| CT + ScalePrinter integration | [50265851275](https://github.com/igor365days/CT/actions/runs/50265851275) | PASS |
| CT platform validation and delivery | [50265851155](https://github.com/igor365days/CT/actions/runs/50265851155) | PASS |
| CT release dry-run | [50265851245](https://github.com/igor365days/CT/actions/runs/50265851245) | PASS |

Verification scope on `8618cb2`:

- Native catalog/generator tests passed.
- Production C++ localization API and a separate APPLICATION consumer translation unit were compiled and executed in the host test harness.
- Generated browser API was executed in Node VM for all 265 catalog messages in `en`, `uk` and `ru`; stable-key lookup, legacy exact/substring compatibility, fallback, unknown keys and locale switching passed.
- Static checks cover dashboard stable keys, all 39 page-header calls, network/Wi-Fi stable-key migration and browser resource wiring.
- Standalone CT compiled for ESP32-C3 and Classic ESP32.
- CT + ScalePrinter integration compiled for both targets.
- Standalone delivery archive, manifest and checksums were assembled and verified.
- Release dry-run passed. Stable publication was skipped as expected; no new stable release was created by this workflow.
- Browser interaction and physical behavior of this localization candidate have not yet been confirmed.

### Catalog and runtime resource split at foundation revision

The UTF-8 JSON catalog contained **265 messages**:

- 146 `ct.legacy.*` browser compatibility aliases.
- 119 descriptive stable keys.

Generated resources:

- C++ PROGMEM lookup table: 119 stable keys only.
- Browser JavaScript resource: all 265 messages, including 146 legacy aliases.
- Legacy aliases are not duplicated in the C++ table.
- Runtime JSON parsing, heap-backed translation maps and background localization tasks are not used.

The existing CT-owned locale preference, NVS persistence, English default/fallback and three-language selector remain in place. The `commonTranslate(source)` compatibility entry point remains until every legacy caller is migrated.

### Foundation resource comparison

Baseline and candidate use Arduino ESP32 core 3.3.12, `min_spiffs`, matching FQBNs and comparable build identities.

| Target | Main Flash | Candidate Flash | Delta | Main static RAM | Candidate static RAM |
|---|---:|---:|---:|---:|---:|
| ESP32-C3 | 1,217,981 B | 1,252,733 B | +34,752 B (+2.85%) | 40,368 B | 40,368 B |
| Classic ESP32 | 1,132,068 B | 1,165,280 B | +33,212 B (+2.93%) | 49,952 B | 49,952 B |

Static RAM is unchanged. These are build metrics only; they are not runtime heap, stack or CPU measurements.

### Migration coverage at foundation revision

Stable-key migration covers:

- shared navigation, language selector and dashboard cards;
- all 39 CT page headers;
- network overview and connection state;
- Wi-Fi setup form, IP/DNS settings and port-forwarding controls;
- Wi-Fi profile list, selection, editing and connection confirmation.

Remaining CT scope includes network-save result messages, diagnostics, device identity, security, maintenance/OTA and other dynamic messages. Existing legacy translation remains active for unmigrated strings. ScalePrinter's catalog and UI remain a separate APPLICATION task.

### Next incremental migration — network save outcomes

Work branch: `feat/network-save-localization`.

Current implementation adds 20 catalog entries (total 285) and migrates 19 user-visible strings in the network-configuration result path to the public C++ localization lookup. This includes profile persistence errors, restoration outcomes, connection success/failure, saved-configuration confirmation and restart instructions.

A regression check was added to `tests/native/test_localization_runtime.py` to require all 19 stable keys in firmware and catalog, with `en`, `uk` and `ru` values. The new branch has not yet completed native tests, generated-resource verification or firmware builds. Do not mark this group complete until CI on its exact head passes for both supported standalone targets and the integration workflow.

### Test package

The foundation package produced by the successful platform run is attached to [CI artifact 17213160436](https://github.com/igor365days/CT/actions/runs/50265019062). It contains the standalone ESP32-C3 and Classic ESP32 firmware binaries and `SHA256SUMS.txt`. Confirm that the artifact's source commit is the package source before using it as the physical test candidate.

No PR merge or stable release operation has been performed for PR #31. Keep `commonTranslate(source)` until all legacy callers are migrated.


### Incremental status-page migration — PR #34

- PR [#34](https://github.com/igor365days/CT/pull/34), branch `feat/status-page-localization`, based on the network save-result migration branch.
- Adds 60 CT-owned stable catalog messages (catalog total: 345) and migrates the controller `/status` page to the public C++ localization lookup.
- Coverage includes platform lifecycle, CT and APPLICATION identity/build metadata, controller identity, uptime, heap and stack diagnostics, Flash/OTA and network status.
- Diagnostic calculations, sampling-on-request behavior, numeric values, FreeRTOS stack units and existing runtime APIs are unchanged. No timer, task, background sampler, buffer or new runtime allocation was added.
- Native regression coverage checks all status keys and all three locale values, and guards the existing heap/stack diagnostic APIs.
- Static source/catalog review passed. CI and both firmware builds remain unverified because repository workflows do not trigger for PRs targeting intermediate feature branches.


### CI feedback and test correction — 2026-12-18

- The combined validation PR #35 triggered the repository workflows after being marked ready for review.
- Initial localization validation exposed a test-only defect: the new status-page regression check used `json.loads` without importing `json`.
- The test file was corrected to import `json`. The failure did not establish a firmware defect; all 13 pre-existing catalog tests completed successfully before the missing-import exception.
- Revalidation is required on the new exact head before any PASS is recorded.


## Exact-head combined candidate verification — 2026-12-18

The combined CT localization candidate has now passed all principal CI checks on source HEAD `02d6ac374338cef68a668c2ea607ffe3ce6ee059`, exposed through validation-only PR [#35](https://github.com/igor365days/CT/pull/35):

| Check | Workflow run | Result |
|---|---:|---|
| Catalog, runtime tests and deterministic generated-resource comparison | [50272214463](https://github.com/igor365days/CT/actions/runs/50272214463) | PASS |
| Native tests, standalone ESP32-C3 and Classic ESP32, delivery assembly | [50272214537](https://github.com/igor365days/CT/actions/runs/50272214537) | PASS |
| CT + ScalePrinter integration compile, both targets | [50272214462](https://github.com/igor365days/CT/actions/runs/50272214462) | PASS |
| Release dry-run, both standalone targets and package verification | [50272214662](https://github.com/igor365days/CT/actions/runs/50272214662) | PASS; stable publication skipped |

The generator check confirms the committed `ct_localization_generated.h` and `ct_localization_generated.js` are byte-for-byte consistent with `tools/localization/build_catalogs.py` for `en,uk,ru`. The catalog has 345 messages. No runtime JSON parsing or additional localization task was introduced.

The candidate's compile-time resource profile (Arduino ESP32 core 3.3.12, `min_spiffs`) is:

| Target | Main baseline Flash | Candidate Flash | Delta | Static RAM delta |
|---|---:|---:|---:|---:|
| ESP32-C3 | 1,217,981 B | 1,282,963 B | +64,982 B (+5.34%) | 0 B |
| Classic ESP32 | 1,132,068 B | 1,195,584 B | +63,516 B (+5.61%) | 0 B |

Compared with the foundation candidate (265 messages), the network-result and /status migration add 30,230 B on ESP32-C3 and 30,304 B on Classic ESP32; static RAM is unchanged. These are build metrics only, not runtime resource measurements.

The dedicated baseline-audit workflow was initially skipped because it was restricted to PR #31. Its condition has been extended to include validation PR #35; a new exact-head CI run is required to capture the automated baseline audit. This does not invalidate the directly comparable build metrics above, but the automated baseline job is not yet PASS for this candidate.

The standalone delivery package and per-target firmware are available as Actions artifacts from platform run 50272214537 (complete package artifact 17214684664; ESP32-C3 artifact 17215568669; Classic ESP32 artifact 17215384771). The release dry-run also produced complete package artifact 17216036858. No stable tag or release was published.

PR #35 is validation-only and must not be merged. PRs #31, #33 and #34 remain separate and unmerged. Physical OTA installation, locale switching and UI verification on both boards remain outstanding. Keep `commonTranslate(source)` until all legacy call sites are migrated.


### Final exact-head CI and automated baseline audit — 2026-12-18

- Validation PR #35 head: `a6c1318e64bc2c3155c208084571989b77dd7fa9`. The CI jobs build the GitHub-generated PR merge commit `2a6070b971b0239e0a1ccfc789110b15ec9244fd`, recorded in the delivery manifest.
- All five workflows passed for this exact PR head / merge candidate:
  - Localization validation [50274095701](https://github.com/igor365days/CT/actions/runs/50274095701): PASS.
  - Automated main-baseline resource audit [50274095646](https://github.com/igor365days/CT/actions/runs/50274095646): PASS for ESP32-C3 and Classic ESP32.
  - Platform validation and standalone delivery [50274095559](https://github.com/igor365days/CT/actions/runs/50274095559): PASS.
  - CT + ScalePrinter integration [50274095731](https://github.com/igor365days/CT/actions/runs/50274095731): PASS for both targets.
  - Release dry-run [50274095655](https://github.com/igor365days/CT/actions/runs/50274095655): PASS; immutable stable publication skipped.
- The baseline audit workflow was adjusted to run for PR #35 as well as PR #31. It compiled the exact `main` baseline with Arduino ESP32 core 3.3.12 and `min_spiffs`, providing a matched comparison:
  
  | Target | Main Flash | Candidate Flash | Increase | Main static RAM | Candidate static RAM |
  |---|---:|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,981 B | 1,282,963 B | +64,982 B (+5.34%) | 40,368 B | 40,368 B |
  | Classic ESP32 | 1,132,068 B | 1,195,584 B | +63,516 B (+5.61%) | 49,952 B | 49,952 B |

- Platform build log differs by 8–16 bytes in the final sketch-size line due to build identity metadata; the release manifest records the release dry-run compile values of 1,282,963 B (C3) and 1,195,584 B (Classic). Static RAM is unchanged.
- Release dry-run manifest confirms native tests, standalone boundary, both target builds, OTA image magic/chip ID, OTA writer contract, source archive integrity and SHA-256 recalculation all passed. This remains a dry-run, not a stable tag or publication.
- Current platform complete-delivery artifact: [17215739130](https://github.com/igor365days/CT/actions/runs/50274095559/artifacts/17215739130). Individual firmware artifacts: [ESP32-C3 17215069465](https://github.com/igor365days/CT/actions/runs/50274095559/artifacts/17215069465) and [Classic ESP32 17216383796](https://github.com/igor365days/CT/actions/runs/50274095559/artifacts/17216383796). Release dry-run package: [17216666701](https://github.com/igor365days/CT/actions/runs/50274095655/artifacts/17216666701).
- All metrics above are build-time metrics. Physical OTA, locale switching and UI behavior on both controllers are still untested for this candidate.
- PR #35 remains validation-only and unmerged. PRs #31, #33 and #34 remain open and unmerged.


## Stable-key migration: Security, Maintenance, peripheral connections and OTA — 2026-12-21

- Added 49 stable keys under `ct.security.*`, `ct.maintenance.*`, `ct.connections.*` and `ct.ota.*`.
- Migrated server-rendered Security, Maintenance, peripheral-connections and OTA forms to `htmlWriteLocalized()`, which uses the public C++ localization API and HTML escaping.
- The OTA file control now uses a CT-owned localized label and filename text instead of relying on the browser-native file input caption.
- The catalog now contains 394 messages in `en`, `uk`, and `ru`. Generated C++ PROGMEM and browser JS resources were regenerated from the catalog.
- New native regression coverage checks stable-key use and complete translations for all three configured locales.
- The remaining hardcoded dynamic OTA upload messages and Security/connections save-result and validation responses are explicitly outstanding; do not treat this migration as complete coverage of every CT-owned message.


- Follow-up: peripheral-connection save success, parameter validation and save errors now use `ct.connections.*` keys.
- Follow-up: OTA upload authentication, invalid file, update begin/write/abort/finalization errors, success/failure and restart response use `ct.ota.*` keys.
- Catalog size is now 410 messages in `en`, `uk`, and `ru`. Generated firmware and browser resources were regenerated after the additions.
- Security password-change outcomes and Reset/Factory Reset/Restart result pages remain outstanding.


### Security, Maintenance, OTA outcomes — exact-head CI passed (2026-12-21)

- Implementation PR: [#36](https://github.com/igor365days/CT/pull/36), branch `fix/security-maintenance-ota-localization`. Validation-only PR: [#37](https://github.com/igor365days/CT/pull/37). Both remain open and unmerged.
- Exact implementation source head: `c88fc5c6e8acecfb5e8b68182e0cf41557bc76f7`. CI built the PR merge candidate `3b34db2656deda5f45f4e8642e0db7b421176eb9` (PR #37 merge ref); the delivery manifest records this exact build source.
- Catalog: **447 messages** — 146 compatibility aliases and 301 stable-key entries, each available in `en`, `uk`, `ru`. English remains the default/fallback.
- Migrated Security password-change outcomes, Reset/Factory Reset/Restart result pages, browser-side OTA feedback and remaining phrase-based Wi-Fi browser scan/security labels. Generated C++/PROGMEM and browser JS resources match the catalog generator.
- Exact-head CI for PR #37 passed:
  - Localization validation #137: [50769119224](https://github.com/igor365days/CT/actions/runs/50769119224).
  - Standalone CT/native validation and complete delivery #244: [50769119221](https://github.com/igor365days/CT/actions/runs/50769119221).
  - CT + ScalePrinter integration #237, both targets: [50769119518](https://github.com/igor365days/CT/actions/runs/50769119518).
  - Main baseline resource audit #92, both targets: [50769119239](https://github.com/igor365days/CT/actions/runs/50769119239).
  - Release dry-run #158: [50769119228](https://github.com/igor365days/CT/actions/runs/50769119228); stable publication was skipped as expected.
- Matched build profile: Arduino ESP32 core 3.3.12, `min_spiffs`.
  | Target | Main Flash | Candidate Flash | Increase | Static RAM main/candidate |
  |---|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,997 B | 1,324,935 B | +106,938 B (+8.78%) | 40,368 / 40,368 B |
  | Classic ESP32 | 1,132,084 B | 1,236,652 B | +104,568 B (+9.23%) | 49,952 / 49,952 B |
- These are compile-time Flash/static-RAM figures, not runtime heap, stack or CPU measurements. Both candidates remain within the configured application partition. The Flash increase is material and should be observed during physical validation; no runtime resource regression is inferred from unchanged static RAM.
- Complete standalone delivery artifact from platform run #244: artifact [17424821214](https://github.com/igor365days/CT/actions/runs/50769119221/artifacts/17424821214), expires 2027-01-04. Artifact SHA-256: `c1bf961f1f35964dc7519a1bd6be811817d9a000417b82c6e3f568421482d9e3`.
- Downloaded and independently inspected the ZIP: it contains standalone OTA application images for both targets, build manifest, verification report, source archive and SHA256SUMS. All five SHA256SUMS entries were recalculated and matched. The manifest's firmware hashes match the two extracted BIN files; OTA image magic/chip ID and OTA writer contract passed in CI.
- Package build identity: `1.1.0-dev`, build `3b34db26`, source merge commit `3b34db2656deda5f45f4e8642e0db7b421176eb9`. These are OTA application images, not full-flash/merged images and not a stable release.
- Physical OTA, browser locale switching and on-device UI behavior remain untested for this candidate. CI success does not establish physical operation.
- Remaining CT localization backlog includes older login/authentication, device identity and Wi-Fi profile/network result/error paths. Keep the compatibility API until these callers are migrated; do not claim CT-wide localization completion.


### Network save results and profile replacement — exact-head CI passed (2026-12-21)

- PR #39: [network save results and profile replacement](https://github.com/igor365days/CT/pull/39), implementation branch `feat/localization-network-save-results`, open Draft, unmerged. Tested PR head: `ef8a7bd0570e846f1f9314c2516ec08a70a14d93`; delivery manifest merge candidate: `da8b736f2446ff8d80d5d5a943903b4a6aa17e59`.
- Added 19 stable keys for network save validation, profile replacement confirmation, invalid external IP/port feedback, selected-profile errors and connection-result labels/details, including AP password, BSSID, channel, status and access/forwarding labels.
- Migrated the corresponding visible network save/profile replacement and connection-result UI text from hardcoded strings to stable keys. Regression test verifies stable-key use and translation coverage.
- Catalog: **490 messages** — 146 compatibility aliases and 344 stable-key entries, all translated in `en`, `uk`, `ru`. English remains the default/fallback. Generated C++/PROGMEM and browser JavaScript resources were regenerated; independent exact parity reconstruction passed for both.
- Exact-head CI: localization [50778488252](https://github.com/igor365days/CT/actions/runs/50778488252), standalone/native/delivery [50778488267](https://github.com/igor365days/CT/actions/runs/50778488267), integration both targets [50778488588](https://github.com/igor365days/CT/actions/runs/50778488588), main baseline audit both targets [50778488268](https://github.com/igor365days/CT/actions/runs/50778488268), release dry-run [50778488247](https://github.com/igor365days/CT/actions/runs/50778488247): all PASS. Stable publication skipped.
- Build profile Arduino ESP32 core 3.3.12, `min_spiffs`. Main → candidate Flash: ESP32-C3 1,217,989 → 1,341,875 B (+123,886 B / +10.17%); Classic ESP32 1,132,068 → 1,253,272 B (+121,204 B / +10.71%). Static RAM unchanged at 40,368 B (C3) and 49,952 B (Classic). These are compile-time metrics, not runtime measurements.
- Complete OTA package artifact [17428840689](https://github.com/igor365days/CT/actions/runs/50778488267/artifacts/17428840689), ZIP SHA-256 `1da1d71ba66f559ca285b499abfb83d1ef91c505511ce77ce6d042d7ac363ca2`; all five checksum entries independently verified. Build `1.1.0-dev` / `da8b736f`; source merge commit `da8b736f2446ff8d80d5d5a943903b4a6aa17e59`.
- Firmware SHA-256: C3 `64f9afe7c1dd5de99c4bce12281ec581bcade60161d3b19a2d1f870b730fe326`; Classic `73000512231022f837f88147510313feb79cc792d43986ac5849322edd6dc706`. These are OTA application images, not full-flash images or a stable release.
- Physical OTA, locale switching and device UI validation remain outstanding. Do not treat CI as hardware validation or claim CT-wide localization completion.


### Home, status and language feedback — PR #40 validated (2026-12-21)

- PR [#40](https://github.com/igor365days/CT/pull/40), branch `feat/localization-home-status-language-feedback`, Draft/unmerged. Exact CI-tested branch head: `f900f9a67e1f471fdf38fb57d9cf4f9f8bc7d71a`; generated delivery source merge commit: `b093abe986065c17153ab60343e84a3086933969`.
- Added 11 stable keys for application header, language-save result, home board label, network status labels and MB/KB/stack-word units. Migrated home-page board/mode/controller ID/Wi-Fi state/SSID/IP/AP labels, language-save success/failure, remaining status units, gateway/DNS/SSID/IP, CI Build, and both Security error-page return links.
- On language-save failure, the previous locale is restored before rendering the localized error. On success, the new locale is used. Locale persistence, authentication and redirect behavior are unchanged.
- Catalog now contains **501 messages**: 146 compatibility aliases + 355 stable-key entries, complete in `en`, `uk`, `ru`. English remains the default/fallback. Generated C++/PROGMEM and browser JS resources regenerated. Regression test covers new keys, translation completeness and hardcoded-string removal; targeted scan of the main sketch found no non-comment Cyrillic UI strings.
- All exact-head CI workflows passed: localization #147 [50792450421](https://github.com/igor365days/CT/actions/runs/50792450421), standalone/native/delivery #254 [50792450393](https://github.com/igor365days/CT/actions/runs/50792450393), integration both targets #247 [50792450463](https://github.com/igor365days/CT/actions/runs/50792450463), main baseline audit both targets #102 [50792450422](https://github.com/igor365days/CT/actions/runs/50792450422), release dry-run #168 [50792450436](https://github.com/igor365days/CT/actions/runs/50792450436). Stable publication skipped.
- Main → candidate Flash: C3 1,217,997 → 1,343,933 B (+125,936 B / +10.34%); Classic ESP32 1,132,084 → 1,255,356 B (+123,272 B / +10.89%). Static RAM unchanged at 40,368 B (C3) and 49,952 B (Classic). Compile-time metrics only, not runtime.
- Complete OTA artifact [17434188158](https://github.com/igor365days/CT/actions/runs/50792450393/artifacts/17434188158), ZIP SHA-256 `4d261b456cdf22d26a57d51902f2afad1bb83a4694bd20815e19024526b92351`; all five checksum entries independently verified. CT `1.1.0-dev`, build `b093abe9`; C3 firmware SHA-256 `9aebee168c5ce8d8a5b00c3a108baa340d690aca4641fcaa8d4465c66152c1cf`; Classic `84fa5657b0ea956e6474db4758b2e66eefc1c8cc7f3968452bda9a724438daa3`.
- BIN files are OTA application images, not full-flash images. Physical OTA and UI locale switching remain outstanding; CI does not establish physical hardware operation.


### Shared live heap monitor — PR #41 validated (2026-12-21)

- PR [#41](https://github.com/igor365days/CT/pull/41), branch feat/localization-heap-monitor-labels, Draft/unmerged. Exact CI-tested branch head 04ef2d67590c5ea9d5a10ea93cbab437938ce9bc; delivery source merge commit 8568305cf4c53f44bf378bc10396eab57ce70936.
- Migrated initial Heap placeholder and live header monitor labels (Heap, Min, Block, App stack, Q overflow) to stable localization keys. Reused localized KB unit. Fetch-error fallback now uses active locale. /common/heap endpoint, polling cadence, data flow and calculations were not changed.
- Added five stable keys with complete en, uk, ru translations and native regression coverage. Catalog: **506 messages** — 146 compatibility aliases + 360 stable-key entries. Generated C++/PROGMEM and JS resources regenerated.
- All exact-head CI passed: localization #151 [50794270210](https://github.com/igor365days/CT/actions/runs/50794270210), standalone/native/delivery #258 [50794270279](https://github.com/igor365days/CT/actions/runs/50794270279), integration #251 [50794270229](https://github.com/igor365days/CT/actions/runs/50794270229), main baseline #106 [50794270157](https://github.com/igor365days/CT/actions/runs/50794270157), release dry-run #172 [50794270867](https://github.com/igor365days/CT/actions/runs/50794270867). Stable publication skipped.
- Main → candidate Flash: C3 1,217,989 → 1,345,113 B (+127,124 B / +10.44%); Classic ESP32 1,132,068 → 1,256,492 B (+124,424 B / +10.99%). Static RAM unchanged at 40,368 B (C3) and 49,952 B (Classic). Compile-time metrics only.
- Complete OTA package artifact [17435666224](https://github.com/igor365days/CT/actions/runs/50794270279/artifacts/17435666224), ZIP SHA-256 c1644b755a348dc42de306760ab2ca49f3a88f57d79df3f99300f0911ccad96c; all five checksum entries independently verified. Build 1.1.0-dev / 8568305c; C3 firmware SHA-256 c1185c2c836d7d2f35fe76ac6c23004548281cb62fd6178dab6c7ea3c507eddc; Classic 75e9df44250b541396ea5826c1f3aa76a9142e90152e50fc6fef08bca26c55c8.
- OTA images are not full-flash images. Physical OTA and device locale/UI checks remain outstanding; CI does not establish physical operation.


### Remaining plain-text HTTP feedback — PR #42 validated (2026-12-21)

- PR [#42](https://github.com/igor365days/CT/pull/42), branch feat/localization-plain-http-feedback, Draft/unmerged. Exact CI-tested branch head ae480246eef5e04cbe4a1191915fb5d714aaf1a0; delivery source merge commit c75be665f204a89982696f56aa8a626039e52e4c.
- Migrated network-save cancellation, invalid Security request and unavailable common connection-settings plain-text responses to stable keys. HTTP status codes, content types, redirect targets, request validation and API contracts are unchanged. Machine-readable JSON error values remain stable.
- Added three stable keys with complete en/uk/ru translations. Catalog: **509 messages** — 146 compatibility aliases + 363 stable-key entries. Generated C++/PROGMEM and browser JS resources regenerated; native regression coverage checks key references, translations and hardcoded response removal.
- All exact-head CI passed: localization #154 [50795548353](https://github.com/igor365days/CT/actions/runs/50795548353), standalone/native/delivery #261 [50795548445](https://github.com/igor365days/CT/actions/runs/50795548445), integration #254 [50795547636](https://github.com/igor365days/CT/actions/runs/50795547636), main baseline #109 [50795547235](https://github.com/igor365days/CT/actions/runs/50795547235), release dry-run #175 [50795547241](https://github.com/igor365days/CT/actions/runs/50795547241). Stable publication skipped.
- Main → candidate Flash: C3 1,217,989 → 1,346,209 B (+128,220 B / +10.53%); Classic ESP32 1,132,068 → 1,257,560 B (+125,492 B / +11.09%). Static RAM unchanged at 40,368 B (C3) and 49,952 B (Classic). Compile-time metrics only.
- Complete OTA artifact [17436260040](https://github.com/igor365days/CT/actions/runs/50795548445/artifacts/17436260040), ZIP SHA-256 4be68f0ebae857ebcaecd3e30a09620b7296fc09bb0c106024decb2d8b44964a; all five checksum entries independently verified. Build 1.1.0-dev / c75be665; C3 firmware SHA-256 a0aaf0088cb977e0b8e58c822c7f8bc44752c9e77dfc8aff52064f4fa318a08f; Classic 9a8aec8b23ca9e8305592ad9a937cf000fbb4a23a28f003db57ceda920416086.
- OTA images are not full-flash images. Physical OTA and UI locale checks remain outstanding; CI does not establish physical hardware operation.


## Protected POST authentication recovery

A protected POST request cannot safely be used as the post-login redirect target: browsers follow the login redirect with GET, while the original route may accept POST only. CT therefore preserves the original return target only for protected GET requests. If a protected non-GET request has no authenticated session, successful login returns the browser to the controller settings page (`/`); the user can then repeat the intended action. This avoids a misleading 404 without weakening authentication or replaying state-changing requests as GET.

Regression coverage is included in `tests/native/test_localization_runtime.py`.


## Localization foundation — implementation checkpoint

The CT localization foundation and the currently migrated COMMON web interface are implemented in the candidate stack represented by PRs #36–#43. The catalog contains 509 entries: 146 retained compatibility aliases and 363 stable-key messages, with complete English (`en`), Ukrainian (`uk`) and Russian (`ru`) translations. English is the mandatory default/fallback.

Firmware catalog generation is part of the build workflow. The `localization_locales` input defaults to `en,uk,ru`; reduced builds may select `en` or `en,uk`. Only selected locales are compiled into the firmware. Generated C++ and browser-JavaScript catalogs are checked against the source catalog by localization validation.

Exact candidate commit `ef6a211db682dfa9d0b61961cea861279f370471` passed localization validation #157, standalone/native/delivery #264 (ESP32-C3 and Classic ESP32), CT + APPLICATION integration #257 (both targets), release dry-run #178, and main-baseline resource audit #112 (both targets). The complete delivery and per-board OTA artifacts are retained in workflow run #50806965563 until 2027-01-04.

This checkpoint records CI/build validation, not physical device validation. OTA installation, language switching/persistence and authentication recovery still require hardware tests. PRs remain unmerged; this is intentional pending explicit merge approval.

## Web-admin session policy

The web-admin session expires after 30 minutes without user activity. Successful login starts the inactivity window. Actual user interaction in the browser is reported to CT using a throttled event-driven endpoint; authenticated interactive CT requests also refresh the deadline. Background diagnostics and lifecycle/recovery polling are excluded so they cannot keep an unattended session alive. The browser performs no periodic keepalive polling.

When the session expires, the activity endpoint returns HTTP 401 and the browser opens the login page, preserving the current safe GET location. Protected non-GET requests continue to return to the settings page after successful login rather than replaying a state-changing operation as GET. A controller reboot continues to invalidate all previous sessions because the session token is regenerated at boot.

The initial 30-minute timeout is a CT compile-time policy constant. User-configurable timeout settings are not part of this change.
