# CT — current status

Last updated: 2026-12-29. GitHub is the source of truth.

## Repository and product

- Repository: igor365days/CT
- Primary branch: main
- APPLICATION status-renderer fix merged at `d761928fcf34a5f73fd15de9539a8760915d07f1`; subsequent commits on `main` update STATUS documentation only. Query GitHub for the live branch tip.
- The generic APPLICATION build metadata contract was introduced by PR #18 and is present in CT main at commit 1405cfc1d135c4bfc281f1be7341e66b5e9f4db3. Query GitHub for the live main HEAD before integration work.
- PR #1 (ecosystem operating model): merged.
- PR #2 (CT / APPLICATION web boundary): merged.
- PR #3 (standalone CT platform baseline): merged as 714647c43c1a9ede7d56c77e28bc8095577f4c03.
- PR #4 (standalone CT release pipeline): merged as 0e95d6bdb0140da6712e95dbabd75f0ddfac1c10.
- PR #6 (initial CT release policy): merged; superseded and synchronized by PR #11.
- PR #9 (standalone APPLICATION lifecycle): merged as c3cdce10192fb3426023c5761385f1103ef33388.
- PR #10 (Git PR / merge / rollback workflow): merged as 95a337dab58b8873c182ef68f411427011fb32ca.
- PR #11 (CT release policy and CI-only stable release gate): merged as fa788228b3aa6a71bbba6de090d90feefabdc34c.
- PR #12 (remove application-specific CT details and strengthen boundary guard): merged as f4885b29df6c967af1121e89b58c4e94756ebe33.
- PR #13 (refresh CT status after PR #12 and prepare v1.0.0): merged as e6f529ada0db48de439af212fe5859870fff8218.
- PR #14 (finalize CT status and v1.0.0 release candidate record): merged as c01869b3f946a19cb904e51614e9a14aa25a0c00.
- PR #15 (correct final CT status and identify v1.0.0 release candidate): merged as a3d1a04750645f57495f899e94c1abcf6bb525f2.
- PR #18 (generic APPLICATION build identity and /status rendering): merged as 1405cfc1d135c4bfc281f1be7341e66b5e9f4db3.

The primary firmware product is standalone CT. It does not include a concrete APPLICATION and does not require APPLICATION sources.

## Platform boundary

- Hardware is the concrete ESP32 target and its physical resources.
- CT (COMMON) owns controller lifecycle, configuration and storage, networking, HTTP server and authentication, transport services, OTA, diagnostics, and public APPLICATION APIs.
- APPLICATION owns product-specific behavior in its own repository and uses CT through the public API.
- Standalone binding sets CT_HAS_APPLICATION=0; concrete APPLICATION bindings retain the default CT_HAS_APPLICATION=1.
- The lifecycle model includes terminal NOT_SELECTED state for the no-APPLICATION composition.
- In standalone mode CT skips APPLICATION configuration loading, lifecycle queue and worker startup, and APPLICATION lifecycle report/task-exit/heartbeat processing.
- With a concrete APPLICATION, the existing APPLICATION runtime path remains enabled.
- One APPLICATION worker is supported by the current composition. A multi-application dispatcher is not implemented.

## Standalone firmware

- Source: projects/ct_transition_v0_1/
- Generic no-APPLICATION binding: ct_application_binding.h
- Boundary regression check: scripts/check_standalone_ct.sh
- Supported targets: ESP32-C3 and Classic ESP32.
- Build profile: Espressif Arduino core 3.3.12, partition min_spiffs.
- The platform CI runs native CT tests, the targeted source-boundary guard, and standalone firmware compilation for both targets.
- PR #12 made the TCP service documentation generic, renamed the CT development-principles documents, neutralized a native file-storage test fixture, and expanded the source-boundary guard across firmware source, native tests, and CT-only workflows. It did not change firmware runtime behavior or the public API.
- PR #13 and PR #14 changed only docs/STATUS.md.
- The temporary scaleprinter-integration.yml workflow remains an external compatibility check only; it is not part of the standalone CT product or release.

## Release policy and pipeline

The governing policy is in RELEASING.md.

- Versioning: Semantic Versioning MAJOR.MINOR.PATCH, shared by ESP32-C3 and Classic ESP32.
- Development builds are identified by commit SHA and CI run, not by stable version tags.
- Stable tags use immutable vMAJOR.MINOR.PATCH names.
- Successful CI on the exact tagged commit is the stable-release gate. Physical hardware tests are separate and do not block stable publication.
- The tag-triggered workflow is .github/workflows/ct-release.yml. It accepts stable SemVer tags, runs native tests and the standalone boundary check, builds standalone firmware for both targets using Arduino ESP32 core 3.3.12 and min_spiffs, generates build metadata and SHA-256 checksums, and publishes the four defined release assets.
- The first tag-triggered release workflow completed successfully for v1.0.0 on the exact approved commit a3d1a04750645f57495f899e94c1abcf6bb525f2.
- The release metadata marks physical hardware tests as not_performed unless separate evidence is available.

## CI and verification evidence

### PR #12 final merge commit

- Main commit: f4885b29df6c967af1121e89b58c4e94756ebe33.
- CT platform validation run 48752997531, workflow run #40, event push on main: success on the exact merge commit.
- The run completed all three jobs successfully:
  - native-tests: native lifecycle and service contract tests passed;
  - firmware / ESP32-C3: standalone boundary check and firmware compilation passed;
  - firmware / Classic ESP32: standalone boundary check and firmware compilation passed.
- CT + APPLICATION integration run 48742528781, PR run #34 on PR head 2e5b3386f35d3455729a7822cd674b719424372f: success, including both target integration builds. This integration run is evidence for the PR head, not a post-merge run on the merge commit.

### PR #13 documentation validation

- PR #13 head: 1a1090052e9e0bc8d460a55e8056ae040285c96a.
- Platform validation run 48754510862: success; native tests and standalone ESP32-C3 / Classic ESP32 builds passed.
- CT + APPLICATION integration run 48754511161: success for both target integration builds.
- PR #13 was documentation-only. Its merge commit e6f529ada0db48de439af212fe5859870fff8218 has the same Git tree e561734d718c97c2a887bcbccba594218a7affb8 as the CI-tested PR head. The workflow runs were reported on the PR head SHA, not on the merge commit SHA.

### Earlier platform evidence

- PR #11 release-policy synchronization: platform run 48741270803 and integration run 48741270791 passed.
- PR #9 post-merge main validation: platform run 48742136500 and integration run 48742136539 passed on main HEAD c3cdce10192fb3426023c5761385f1103ef33388.
- CI evidence establishes native-test and compile outcomes for the recorded commits, toolchain, targets, and partition profile. It does not establish physical operation or runtime resource margins.

### PR #18 — generic APPLICATION build identity

- PR #18: https://github.com/igor365days/CT/pull/18
- Merge commit on CT main: 1405cfc1d135c4bfc281f1be7341e66b5e9f4db3.
- The optional CT_APP_BUILD_* contract and CT-owned /status rendering are included in main.
- The seven APPLICATION fields remain separate from CT_BUILD_* identity. Standalone CT uses safe empty defaults.
- Reusable integration procedure: docs/APPLICATION_BUILD_INTEGRATION.md; concise contract: docs/BUILD_METADATA.md.
- ScalePrinter integration is validated separately by the APPLICATION repository's exact-HEAD CI and delivery package; CT's standalone release pipeline does not depend on ScalePrinter.
- **Resolved defect — CT PR #19 merged:** six APPLICATION empty-string comparisons in `projects/ct_transition_v0_1/ct_transition_v0_1.ino` now compare against the null character. The fix and source-level regression test are in CT main at merge commit `d761928fcf34a5f73fd15de9539a8760915d07f1`. Native tests, standalone firmware builds for Classic ESP32 and ESP32-C3, and CT + ScalePrinter integration builds passed. ScalePrinter's exact-main integration and both-board physical `/status` verification subsequently passed against this CT merge SHA. The previous `-Wmultichar` / `-Wtype-limits` issue is closed.

## Next stable release — v1.1.0 preparation

- The original stable release v1.0.0 remains immutable at tag `v1.0.0`.
- Following the accumulated compatible platform and build-metadata changes on main, the next release version has been selected as CT 1.1.0.
- Canonical `FIRMWARE_VERSION` is updated to `1.1.0` on branch `release/ct-1.1.0`.
- This is a release-preparation change only. No stable tag or GitHub Release has been created.
- Release candidate validation must run on the exact PR commit for native tests, standalone ESP32-C3 and Classic ESP32 builds, and package generation/verification. The physical tests previously performed on CT 1.0.0 do not constitute physical validation of the new 1.1.0 binary.
- Stable publication remains a separate action after PR review/merge and successful release CI.

## Release state — v1.0.0

- Stable release v1.0.0 is published at https://github.com/igor365days/CT/releases/tag/v1.0.0.
- Tag v1.0.0 points to the approved source commit a3d1a04750645f57495f899e94c1abcf6bb525f2.
- Release workflow run 48764864466 completed with success. Native CT contract tests, standalone boundary validation, ESP32-C3 build, Classic ESP32 build, metadata/checksum generation, and GitHub Release publication all passed.
- All four expected assets are published: ESP32-C3 firmware, Classic ESP32 firmware, build metadata, and SHA-256 checksum file. GitHub reports uploaded asset digests; independent download-and-recompute verification is not recorded here.
- Physical hardware validation is recorded separately below. CI success and release publication are not evidence of physical hardware operation.


## APPLICATION filesystem diagnostics — Issue #53

- Implementation branch: `feature/app-filesystem-diagnostics`; PR [#54](https://github.com/igor365days/CT/pull/54). Not merged.
- Added synchronous `CommonAppFileCapacity` reporting total/used/free bytes; the existing `commonAppFileFreeBytes()` API remains source-compatible and derives from the same snapshot.
- Added `commonAppFileInventoryNext()`: one deterministic, lexicographically ordered direct-child result per call, with path, file/directory flag and file size. A caller-owned continuation path supports root inspection, descent and in-place cursor reuse. Missing/unopenable directories, invalid paths, path overflow and incomplete iteration fail closed.
- The inventory API invokes no APPLICATION callbacks while filesystem handles are open. The existing `commonAppFileFindDirectoryEntry()` predicate signature remains source-compatible; its predicate now runs only after the inventory call has closed all handles.
- Added `commonAppFileRemoveFile()` for one regular file only. No recursive deletion, automatic cleanup, format operation, partition change or data migration is introduced. Initial mount uses `LittleFS.begin(false)`.
- Public contract, path limits, deterministic continuation, failure semantics, shared-slot behavior and APPLICATION ownership requirements: `docs/APPLICATION_FILE_STORAGE.md`.
- Exact PR head `fc880a9d1b3e1b49b93e53240888b04f9a3caef2` passed:
  - Native CT contract tests and standalone firmware builds for ESP32-C3 and Classic ESP32 — [platform validation #341](https://github.com/igor365days/CT/actions/runs/52529443941).
  - Main baseline resource audit for both targets — [baseline audit #183](https://github.com/igor365days/CT/actions/runs/52529443977).
  - CT + ScalePrinter integration builds for both targets — [integration #334](https://github.com/igor365days/CT/actions/runs/52529444095).
  - Standalone CT delivery assembly and verification in platform validation #341. No stable publication is performed by a PR validation.
- Compile-time resource comparison against the same main baseline/profile (Arduino ESP32 core 3.3.12, `min_spiffs`):
  - Classic ESP32: Flash 1,257,864 bytes → 1,257,864 bytes; global RAM 49,952 bytes → 49,952 bytes.
  - ESP32-C3: Flash 1,346,501 bytes → 1,346,509 bytes (+8 bytes); global RAM 40,368 bytes → 40,368 bytes.
  - These are build-time figures, not runtime heap/stack/CPU measurements. No runtime or physical filesystem tests are claimed.
- Physical filesystem validation remains separate. The new API is not a CT `/status` UI feature; APPLICATION-side diagnostic display and ownership-aware cleanup (including ScalePrinter template policy) remain out of scope for this CT PR.

## Open work

- Added generic bounded APPLICATION file API `commonAppFileFindDirectoryEntry()` through PR #52, merged to CT main as `424992997021c469abf6f277c0cf611f86375e79`. It finds one matching entry without exposing LittleFS handles or allocating a directory listing; see `docs/APPLICATION_FILE_STORAGE.md`. ScalePrinter consumes this API for explicit selective cleanup; CT retains ownership of filesystem iteration and handles.

- Continue adoption of `docs/APPLICATION_BUILD_INTEGRATION.md` in APPLICATION repositories; ScalePrinter has adopted the contract and pins CT merge SHA `d761928fcf34a5f73fd15de9539a8760915d07f1`.
- Move the temporary CT-side external-APPLICATION integration check to a generic integration workflow in the APPLICATION repository; retire the temporary CT workflow only after the replacement passes for both targets.
- Extend physical validation only where needed: dedicated OTA update/rollback verification, longer-duration stability, and attached-peripheral tests if/when relevant.

## Physical hardware validation — CT v1.0.0

Physical validation was reported by the user on 2026-12-11 for both supported targets after installing the release firmware. The supplied /status screenshots show CT v1.0.0, COMMON lifecycle: WEB_READY, APPLICATION lifecycle: NOT_SELECTED, normal mode, completed COMMON configuration, and an active Wi-Fi connection. The user confirmed that both controllers operate and restart successfully, and subsequently confirmed that the checks were working.

| Check / observation | ESP32-C3 | Classic ESP32 |
|---|---|---|
| Board identification | ESP32-C3 | ESP32-D0WD-V3 |
| CT version | 1.0.0 | 1.0.0 |
| COMMON lifecycle | WEB_READY | WEB_READY |
| APPLICATION lifecycle | NOT_SELECTED (expected standalone state) | NOT_SELECTED (expected standalone state) |
| Wi-Fi | Connected; RSSI -53 dBm in screenshot | Connected; RSSI -21 dBm in screenshot |
| Web status page | Displayed | Displayed |
| Restart / continued operation | User-confirmed working | User-confirmed working |
| Configuration after power cycle | User-confirmed working | User-confirmed working |

### Runtime snapshots from /status

Values are observations at page-open time, not controlled stress-test results.

| Metric | ESP32-C3 | Classic ESP32 |
|---|---:|---:|
| Free heap | 182 KB | 211 KB |
| Minimum free heap since boot | 155 KB | 193–194 KB |
| Largest free heap block | 111–112 KB | 107–108 KB |
| Free loop-task stack minimum | 4700 words | 4768 words |
| Firmware size reported by device | 1189 KB | 1105 KB |
| OTA space reported by device | 1920 KB | 1920 KB |
| APPLICATION task | Not created | Not created |
| APPLICATION queue overflows | 0 | 0 |

The small variation between the page header and detailed memory panel reflects separate live snapshots. Stack values are FreeRTOS words, not bytes. CPU usage, long-duration stability, and a dedicated OTA update/rollback cycle were not independently measured in this test record. The physical validation does not change the CI-only stable-release gate or the immutable v1.0.0 release assets.

## Resource and verification limits

- Previously recorded Flash/global RAM figures are compile-time measurements only.
- Runtime heap observations from the two live status pages are recorded above. They are point-in-time snapshots, not long-duration minima or controlled benchmark results.
- CPU utilization and dedicated stack high-water measurements were not recorded.
- Physical tests are user-reported and supported by the supplied status-page screenshots; no independent lab instrumentation or raw serial logs are available.


## Standardized standalone CT delivery — validated on hardware

- Implementation branch: feat/standard-ct-delivery; PR #21 merged into main as `dd0220a5a4c245f58d7327cefe6782cb03fafb42` on 2026-12-17.
- Tested PR commit: 2aa6cd1c0bbb931ffaefce5fa02b2079afa6d65b (stable dry-run package source SHA: c4c132fe643b99016991fe85a5b190aea445d762).
- The standardized delivery package contains standalone OTA firmware for ESP32-C3 and Classic ESP32, a common CT source archive, build manifest, SHA256SUMS and verification report.
- CI on the tested PR commit passed native tests, standalone firmware builds for both targets, CT + ScalePrinter integration builds for both targets, and stable package dry-run generation and verification.
- The generated stable dry-run artifact was independently downloaded and checked: package checksum, internal SHA256SUMS, SOURCE ZIP integrity and source identity, and OTA image headers/chip IDs passed.
- The user physically installed the corresponding firmware on ESP32-C3 and Classic ESP32 and confirmed that all planned checks passed, including OTA operation, restart/configuration recovery and system Web interface operation.
- The supplied /status screenshots show CT 1.0.0, build type ct-release, source branch feat/standard-ct-delivery, CI build #6, source commit c4c132fe643b99016991fe85a5b190aea445d762, COMMON lifecycle WEB_READY, APPLICATION lifecycle NOT_SELECTED, completed COMMON configuration and active Wi-Fi.
- Both controllers were identified correctly: ESP32-C3 at 192.168.1.104 and Classic ESP32 (ESP32-D0WD-V3) at 192.168.1.105.
- Runtime /status snapshots at page-open time:
  - ESP32-C3: free heap 182 KB, minimum free heap 155 KB, largest block 111 KB, loop-task stack minimum 4700 words, firmware 1189 KB.
  - Classic ESP32: free heap 211 KB, minimum free heap 194 KB, largest block 107 KB, loop-task stack minimum 4720 words, firmware 1105 KB.
- These memory figures are point-in-time device observations, not controlled stress-test or long-duration measurements. No CPU utilization or independent lab instrumentation was recorded.
- Physical test results are user-reported and supported by the supplied /status screenshots; no raw serial logs are available.
- No stable tag or GitHub Release was created by this PR workflow. The release publication job was skipped for dry-run.
- Remaining release-protection limitation: GitHub tag ruleset protecting v* against updates/deletion is not configured; workflow-level checks are additional safeguards, not an absolute replacement.
- Acceptance checks for this PR are complete based on CI, package verification and user-reported physical validation. PR #21 was merged after explicit user approval. Stable tag creation and GitHub Release publication remain separate actions and have not been performed.


## Stable release CT v1.1.0 — published

- Published: 2026-12-17; GitHub Release: https://github.com/igor365days/CT/releases/tag/v1.1.0.
- Release tag `v1.1.0` points directly to approved source commit `cf10b4baeeb4110630ab2f2edaff6238ca26d534`.
- PR #22 prepared the version; PRs #23–#26 resolved one-time tag/dispatch issues. The final standard release run was CT release workflow #15, run ID `50058574471`, on main workflow commit `a9aa7443715dd977096616ed77c49d606d4a8b13`.
- All release jobs passed: native contract tests, standalone ESP32-C3 build, standalone Classic ESP32 build, complete package assembly/verification, and immutable GitHub Release publication.
- Published assets: ESP32-C3 BIN, Classic ESP32 BIN, SOURCE ZIP, BUILD MANIFEST, SHA256SUMS and VERIFICATION report.
- The one-time helper workflow `.github/workflows/publish-ct-1.1.0-tag.yml` is not part of the future release process. Future releases use the normal tag-triggered `ct-release.yml` path documented in `docs/RELEASING.md`.
- Physical validation of CT v1.1.0 has been performed, as confirmed by the user. The STATUS record does not yet contain a detailed per-board test matrix or individual measurements for this release; those results should not be inferred from the v1.0.0 validation record.
- Documentation history and CI evidence: PR [#28](https://github.com/igor365days/CT/pull/28) was merged into `main` by merge commit `063c2ab10b31a127e75cd61812392f4793932acb`. The following checks ran against PR head `fed3d81a8a124d9f3f6155cd74ad7babdf761395` (not against the merge commit):
  - Platform CI [run #103](https://github.com/igor365days/CT/actions/runs/50071212847): passed native CT contract tests, standalone ESP32-C3 and Classic ESP32 builds, and delivery/package checks.
  - Release CI [run #17](https://github.com/igor365days/CT/actions/runs/50071212883): passed native tests, both standalone target builds, and package assembly/verification. The release publication job was skipped as expected for a PR validation run; this was not a release publication.
  - CT + ScalePrinter Integration CI [run #97](https://github.com/igor365days/CT/actions/runs/50071213034): passed integration compilation for ESP32-C3 and Classic ESP32.
- These CI results establish the recorded test and compilation outcomes for the PR head only. They do not establish physical operation or runtime resource margins for CT v1.1.0. Physical validation is recorded separately above based on user confirmation; no per-board measurements for v1.1.0 are available in this record.


## APPLICATION localization standard — documentation PR

- Added `docs/APPLICATION_LOCALIZATION.md` as the normative developer contract for all APPLICATION repositories.
- The guide covers catalog ownership/schema, namespace and stable-key rules, C++/browser APIs, dynamic placeholders and output escaping, build-time catalog composition, locale fallback, CI checks, physical acceptance boundaries, and a repeatable migration sequence.
- Linked the standard from `docs/APPLICATION_BUILD_INTEGRATION.md`.
- CT main remains standalone and APPLICATION-independent. This documentation change does not add application catalog files or alter firmware/runtime behavior.
- Dependency note: the localization runtime/generator are being consolidated in `feat/localization-platform-completion`; they are not yet in CT main. The guide requires an exact approved CT commit containing the complete localization contract before an APPLICATION uses it.
- Documentation PR [#47](https://github.com/igor365days/CT/pull/47) was merged into main as `3aa42f5c2bd458ff2005b03a567119c84bda846f`.

## Localization platform completion — current checkpoint (2026-12-21)

- CT main baseline: `3aa42f5c2bd458ff2005b03a567119c84bda846f`. The implementation is being consolidated separately; main remains unchanged until review and explicit merge approval.
- Candidate source includes the existing CT locale selector and NVS persistence, C++/browser localization API, 509-message catalog (363 stable keys + 146 legacy browser aliases), deterministic generator, generated resources, and standalone/integration build wiring.
- Candidate exact head `9afac11d81dfc1d99a1f32fffd60fcbbf708ca67` passed localization validation #159, platform/native/delivery #266 for ESP32-C3 and Classic ESP32, CT + ScalePrinter integration #259 for both targets, baseline resource audit #114 for both targets, and release dry-run #180 (stable publication skipped).
- Clean consolidation branch `feat/localization-platform-completion` is based on the current main and adds application-catalog composition coverage plus catalog validation to the regular platform and release native-test suites. Generated C++/JavaScript catalog resources are not committed: native tests generate them in temporary directories, and firmware workflows generate them only in the staged sketch. Fresh CI on its exact PR head is required.
- Physical acceptance remains outstanding on both boards: OTA installation, switching `en/uk/ru`, persistence after restart/power-cycle, and recovery after session expiry during `/language-save` POST.
- Do not update ScalePrinter's production CT pin until the implementation is merged and the exact resulting CT main SHA is approved. Do not merge the validation-only PR #44 or publish a stable release as part of this work.

## Localization physical acceptance update — 2026-12-22

- The user installed and tested CT 1.1.0-dev candidate build `7543cb60` on ESP32-C3 (delivery source commit `7543cb60f772e677c41de3b66fd4d3fe3c8af406`).
- The user confirmed that the interface switches correctly to the selected locale in different interface modes.
- The user explicitly confirmed that the language selector always displays native language names, independent of the active UI locale: `English`, `Українська`, `Русский`.
- This closes the reported physical UI acceptance item for locale switching and selector labels on the tested ESP32-C3.
- The user additionally confirmed that physical acceptance on Classic ESP32 and recovery after web-session expiry during `/language-save` are successful. These checks are accepted as user-confirmed; no independent lab logs or measurements were supplied.
- Exact candidate CI after the selector fix and regression-test update: localization validation #173, platform validation/delivery #282, CT + ScalePrinter integration #275, localization baseline resource audit #128, and CT release dry-run #196 — all passed. Stable publication was not performed.
- PR #48 remains Draft and unmerged; CT main and the ScalePrinter production CT pin remain unchanged.


## LittleFS capacity on /status — merged and physically accepted

- PR #54 was squash-merged into `main` as `0b2ff093f285d11f7d5e51fa8292875266e4269e`. The implementation was validated in CI merge candidate `32009e1edb50da7054e40022e4244a9f6872acf5` before merge.
- The authenticated `/status` page displays LittleFS total, used and free capacity using one synchronous CT-owned `commonAppFileCapacity()` snapshot per request. Values are shown in KiB, separately from Heap, physical Flash, firmware size and OTA free space.
- API failure is rendered as unavailable, not as zero. Labels are localized in English, Ukrainian and Russian. No polling or background task was added.
- CI passed: native CT tests, standalone ESP32-C3 and Classic ESP32 builds, localization validation, resource baseline audit, CT + ScalePrinter integration and complete delivery verification. Platform run #345: https://github.com/igor365days/CT/actions/runs/52532938809.
- Build-time resource comparison against PR base SHA `8460e078887e58c15e20f91b861c69ab157a16bd`, Arduino ESP32 core 3.3.12, `min_spiffs`, locales `en,uk,ru`:
  - ESP32-C3: Flash 1,346,501 → 1,383,511 bytes (+37,010); global RAM 40,368 → 40,504 bytes (+136).
  - Classic ESP32: Flash 1,257,864 → 1,290,564 bytes (+32,700); global RAM 49,952 → 50,096 bytes (+144).
  - These are compile-time figures only, not runtime Heap/stack/CPU measurements. The comparison covers the complete PR merge candidate, not an isolated measurement of the five localization labels or status block.
- Complete development delivery archive: workflow run #345, artifact `18149736536`; six expected files and all five SHA-256 entries independently recalculated successfully. Physical hardware validation remains outstanding.


## LittleFS physical acceptance — 2026-12-29

- The user installed the PR #54 development build from CI run #345 and supplied /status screenshots from both supported targets. Both identify source commit 32009e1edb50da7054e40022e4244a9f6872acf5, CT v1.1.0-dev and CI build #345.
- LittleFS capacity is displayed correctly on both boards and the reported values satisfy Total = Used + Free:

| Metric | ESP32-C3 | Classic ESP32 (ESP32-D0WD-V3) |
|---|---:|---:|
| LittleFS total | 128 KB | 128 KB |
| LittleFS used | 96 KB | 116 KB |
| LittleFS free | 32 KB | 12 KB |
| Free Heap at page snapshot | 182 KB | 210 KB |
| Minimum free Heap since boot | 152 KB | 193 KB |
| Largest free Heap block | 111 KB | 107 KB |
| Loop-task free stack minimum | 4700 words | 4752 words |
| Firmware size reported by device | 1351 KB | 1260 KB |
| Free OTA space | 1920 KB | 1920 KB |

- This closes physical acceptance of the LittleFS /status capacity display for ESP32-C3 and Classic ESP32. The values are point-in-time observations from user-provided screenshots, not controlled stress tests or long-duration measurements. Inventory iteration, file removal, OTA update/rollback and filesystem failure recovery were not exercised by these screenshots.
- After the documentation commit at PR head 786ac34fe718f4e94ce1c93baa089ac8b73939dc, all repeated CI workflows passed: platform validation #52535749946, localization validation #52535749952, localization baseline audit #52535750057, CT release validation #52535749941 and CT + ScalePrinter integration #52535750131.
- Physical capacity-display acceptance is complete on both targets. PR #54 is merged; no stable tag or release was created by that PR.


## Web session idle timeout — current-main candidate

- Adds a server-enforced 30-minute inactivity limit for the web-admin session. The successful login initializes the deadline; wrap-safe elapsed-time comparison enforces expiry.
- Actual browser interaction (pointer, keyboard, touch, input/change/submit and scroll) sends event-driven activity reports, throttled to at most one per minute. No periodic keepalive task or timer is introduced.
- Authenticated interactive protected requests also refresh the deadline. Background heap diagnostics, APPLICATION action-status polling and OTA/restart recovery probes are excluded.
- Expired sessions return HTTP 401 from the activity endpoint; the browser returns to login while preserving the current safe GET page. The public login page does not send activity reports.
- The existing boot-scoped session token, protected POST safe-GET recovery, password handling, NVS, localization, and CT/APPLICATION boundary remain unchanged.
- Ported from the previously validated PR #45 implementation onto current main after the localization/authentication stack had landed. Exact PR-head CI passed: native CT tests, standalone ESP32-C3 and Classic ESP32 builds/delivery, CT + ScalePrinter integration on both targets, localization validation, main-baseline resource audit and release validation (stable publication skipped). Runs: platform #52540658713; integration #52540658721; localization #52540658497; resource baseline #52540658604; release #52540658567.
- Exact merge-candidate source commit from the verified delivery manifest: 99852a7e8abb407b3757673c034d343fb36f8dfb (PR head 840832a3269acaf941ecd59b44a5027d380594b7). Complete six-file delivery artifact: [18152832997](https://github.com/igor365days/CT/actions/runs/52540658713/artifacts/18152832997). ZIP and source ZIP integrity passed; all five SHA-256 entries matched; OTA image magic and chip IDs were independently verified.
- Current-main compile resource comparison, Arduino ESP32 core 3.3.12 / min_spiffs: ESP32-C3 Flash 1,383,511 → 1,385,043 B (+1,532 B), static RAM 40,504 → 40,512 B (+8 B); Classic ESP32 Flash 1,290,548 → 1,292,080 B (+1,532 B), static RAM 50,096 → 50,104 B (+8 B). These are build-time metrics only, not runtime Heap/Stack/CPU measurements.
- Physical OTA and 30-minute expiry/refresh behavior remain unverified on hardware. The timeout is a compile-time 30-minute CT policy, not a user-configurable setting. PR #55 remains Draft and unmerged.
