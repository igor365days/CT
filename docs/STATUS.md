# CT — current status

Last updated: 2026-12-18. GitHub is the source of truth.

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

## Open work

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


## Localization — PR #31 implementation and current verification

- PR [#31](https://github.com/igor365days/CT/pull/31), foundation branch `feat/localization-foundation`; last verified foundation commit `8618cb2b65d64c43ec6cb05ec593909eafadb8c4`.
- Main baseline remains `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`.
- PR #31 remains open, mergeable and unmerged. PR #30 remains open and untouched.
- All five CI workflows passed on exact foundation HEAD `8618cb2`:
  - Localization validation [50265851169](https://github.com/igor365days/CT/actions/runs/50265851169).
  - Baseline resource audit [50265851178](https://github.com/igor365days/CT/actions/runs/50265851178).
  - CT + ScalePrinter integration [50265851275](https://github.com/igor365days/CT/actions/runs/50265851275), both targets.
  - Standalone CT platform validation and delivery [50265851155](https://github.com/igor365days/CT/actions/runs/50265851155), both targets.
  - CT release dry-run [50265851245](https://github.com/igor365days/CT/actions/runs/50265851245); successful, stable publication skipped.
- Native/runtime evidence on `8618cb2`: native catalog tests passed; production C++ localization runtime API and separate APPLICATION consumer translation unit passed in host harness; Node VM covered all 265 generated messages in `en`, `uk`, `ru`, including fallback, legacy compatibility and locale switching.
- Foundation catalog: 265 messages (146 legacy aliases + 119 stable keys). C++ PROGMEM stores 119 stable keys; browser JavaScript stores all 265 messages.
- Foundation migration coverage: navigation, language selector, dashboard, 39 page headers, network overview, Wi-Fi setup and profiles.
- Foundation build metrics (Arduino ESP32 core 3.3.12, `min_spiffs`):
  
  | Target | Main Flash | Candidate Flash | Delta | Main static RAM | Candidate static RAM |
  |---|---:|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,981 B | 1,252,733 B | +34,752 B (+2.85%) | 40,368 B | 40,368 B |
  | Classic ESP32 | 1,132,068 B | 1,165,280 B | +33,212 B (+2.93%) | 49,952 B | 49,952 B |

- These are compile-time metrics, not runtime heap/stack/CPU measurements.
- Foundation delivery artifact: [17213160436](https://github.com/igor365days/CT/actions/runs/50265019062/artifacts/17213160436). Verify artifact source metadata before physical installation. Browser interaction and physical testing of this localization candidate are outstanding.
- **Active incremental work branch:** `feat/network-save-localization`. It adds 20 catalog messages (catalog total 285), migrates 19 network save/profile result strings to the public C++ lookup API, and adds regression coverage in `tests/native/test_localization_runtime.py`. This branch has not yet completed CI; its firmware is not verified.
- Next after this group: diagnostics/status, device identity, security, maintenance/OTA, then remaining JavaScript confirmations/errors/dynamic strings. Keep `commonTranslate(source)` until every legacy caller is migrated.
- ScalePrinter catalog migration is separate APPLICATION work and must not be added to standalone CT.
- No PR merge or new stable release operation has been performed.


## Localization progress — 2026-12-18

- Foundation PR #31 remains open against `main`; no merge or stable release has been performed.
- PR #33 adds 20 network-save outcome messages and migrates 19 result strings. Exact head: `a7180318eaea453be0b867226ff7ebacccb4e2a0`.
- PR #34 adds 60 status-page messages and migrates controller diagnostics. Exact head: `f8a22eda53573369bb31146815747e3fb15bf096`.
- Current status catalog total: 345 messages (265 foundation + 20 network-save + 60 status page).
- PR #33 and #34 target intermediate feature branches. Existing CI workflows only trigger for PRs targeting `main` or `docs/ecosystem-operating-model`; therefore neither PR currently has Actions runs. No native-test or firmware-build PASS is claimed for these incremental heads.
- Both incremental PRs are CT-only. No ScalePrinter catalog/source is included. No changes were made to network persistence, diagnostic calculations, sampling behavior or task/resource profile.
- Physical testing remains outstanding for the localization candidate. Previously confirmed physical validation applies to CT v1.1.0, not these new localization changes.
- Next: establish a safe CI route for the feature-branch stack (or validate a combined candidate on a dedicated main-target validation branch), then continue with device page, security/authentication and maintenance/OTA messages.


## Combined localization validation candidate

- Validation-only PR [#35](https://github.com/igor365days/CT/pull/35) exposes the complete stack through the current status-page migration to the existing `main`-targeted CI.
- Exact source head before this documentation synchronization: `40f8d989afe599534cdd321df798c20d2e774cdb`.
- PR #35 is not a release PR and must not be merged. Component PRs #31, #33 and #34 remain independently open.
- CI results must be read from workflows attached to the latest PR #35 head; earlier foundation results do not verify the new catalog or status-page migration.


### Validation follow-up

- Combined PR #35 initial CI run exposed missing `import json` in the new `/status` regression check. Corrected in commit `c771646d734805b2b87ceca6df9a5f8600a5c0a3`.
- The initial run's 13 existing catalog tests passed; the overall localization and native jobs failed at the new check due to the missing import. This is a test harness defect, not evidence of a firmware failure.
- Awaiting exact-head rerun; no candidate build is yet accepted.


## Localization candidate — exact-head CI verification (2026-12-18)

- Combined validation PR [#35](https://github.com/igor365days/CT/pull/35), source branch `feat/status-page-localization`, verified source HEAD: `02d6ac374338cef68a668c2ea607ffe3ce6ee059`.
- The catalog contains 345 CT messages: 265 foundation messages, 20 network-save outcome messages and 60 /status diagnostics messages. Locales: `en`, `uk`, `ru`; English remains the mandatory default/fallback.
- Exact-head CI:
  - Localization validation [run 50272214463](https://github.com/igor365days/CT/actions/runs/50272214463): PASS; generator output matches both committed generated resources.
  - Platform validation and delivery [run 50272214537](https://github.com/igor365days/CT/actions/runs/50272214537): PASS; native tests, standalone ESP32-C3, standalone Classic ESP32 and complete delivery assembly.
  - CT + ScalePrinter integration [run 50272214462](https://github.com/igor365days/CT/actions/runs/50272214462): PASS for both targets. This is integration compile evidence only; APPLICATION is not part of the standalone CT package.
  - Release dry-run [run 50272214662](https://github.com/igor365days/CT/actions/runs/50272214662): PASS; native tests, both standalone targets, package verification. Stable tag/release publication was skipped as expected for a PR dry-run.
- Compile-time resource profile, Arduino ESP32 core 3.3.12, `min_spiffs`:
  
  | Target | Main baseline | Localization candidate | Delta | Main static RAM | Candidate static RAM |
  |---|---:|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,981 B | 1,282,963 B | +64,982 B (+5.34%) | 40,368 B | 40,368 B |
  | Classic ESP32 | 1,132,068 B | 1,195,584 B | +63,516 B (+5.61%) | 49,952 B | 49,952 B |

- Relative to the 265-message foundation candidate, the additional 80 messages and migrations add 30,230 B (+2.41%) on ESP32-C3 and 30,304 B (+2.60%) on Classic ESP32; static RAM remains unchanged on both targets.
- These are build-time Flash/static-RAM figures, not runtime heap, stack or CPU measurements. The dedicated automated baseline audit was skipped by its PR-number condition in these runs; its condition has now been extended to include validation PR #35 so the main baseline can be compiled and measured in the next exact-head run.
- Standalone delivery artifact: [complete package from platform run 50272214537](https://github.com/igor365days/CT/actions/runs/50272214537/artifacts/17214684664). Individual firmware artifacts: ESP32-C3 [17215568669](https://github.com/igor365days/CT/actions/runs/50272214537/artifacts/17215568669), Classic ESP32 [17215384771](https://github.com/igor365days/CT/actions/runs/50272214537/artifacts/17215384771).
- The release dry-run also produced a separately verified complete package: [artifact 17216036858](https://github.com/igor365days/CT/actions/runs/50272214662/artifacts/17216036858). No stable tag or GitHub Release was created.
- Artifacts are temporary GitHub Actions artifacts with expiration; use the platform complete-delivery package for physical OTA testing. Confirm the manifest/source SHA and SHA256SUMS after download.
- PR #35 remains validation-only and must not be merged. Component PRs #31, #33 and #34 remain open and unmerged. Physical OTA and UI validation of this localization candidate remain outstanding.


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


## Security, maintenance, connections and OTA localization — 2026-12-21

- Implementation branch: `fix/security-maintenance-ota-localization`, based on validation candidate `d1e0696cb346361718608d767d6604ea57e24b52`; no merge to `main`.
- Added 49 stable CT localization keys for Security, Maintenance, peripheral connections and OTA UI. Catalog total: 394 messages; locales remain `en`, `uk`, `ru`; English remains mandatory default/fallback.
- Migrated the Security form, Maintenance page, CT peripheral-connections page and OTA upload page to the shared escaped C++ localization writer. Added a CT-owned file picker label and filename display so its visible text is independent of the browser's native UI language.
- Updated generated C++/PROGMEM and browser JavaScript localization resources. No runtime JSON parsing, new task, timer or translation subsystem was introduced.
- Added native regression assertions for the new keys, all three translations, page-handler API usage and the localized OTA filename control.
- Native tests, generated-resource parity, ESP32-C3/Classic firmware builds and full CI have not yet run on this branch. No firmware artifact is approved for physical OTA testing.
- Remaining audit: localized dynamic OTA progress/success/error messages, Security save-result responses, and validation/error responses on the peripheral-connections save handler still require review/migration. This change addresses the hardcoded strings visible in the supplied screenshots and the associated page forms, but is not yet a claim that every CT-owned string has been migrated.


- Follow-up implementation (2026-12-21): migrated the peripheral-connections save success page and all parameter-validation/save-error responses to stable localization keys. Added five localized validation/error keys.
- Follow-up implementation (2026-12-21): migrated OTA upload authentication, invalid-file, begin/write/abort/finalization errors and success/failure/restart response text to stable localization keys. Added eleven localized OTA outcome keys.
- Current catalog size: 410 messages; locales `en`, `uk`, `ru`. Generated resources were regenerated from the catalog after these additions.
- The remaining known untranslated CT-owned responses include Security password-change outcomes and Reset/Factory Reset/Restart result pages. These are not included in this PR scope and remain an explicit next migration group.


## Localization — Security, Maintenance and OTA candidate verified (2026-12-21)

- Implementation PR #36: `fix/security-maintenance-ota-localization`, open Draft, unmerged. Validation-only PR #37: open, unmerged. `main` remains unchanged at `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`.
- Implementation source head: `c88fc5c6e8acecfb5e8b68182e0cf41557bc76f7`. Exact CI package source is PR #37 merge candidate `3b34db2656deda5f45f4e8642e0db7b421176eb9`.
- Catalog: 447 messages (146 compatibility aliases + 301 stable keys), locales `en`, `uk`, `ru`.
- Exact-head PASS: localization validation [50769119224], standalone CT/native/delivery [50769119221], CT + ScalePrinter integration both targets [50769119518], main baseline resource audit both targets [50769119239], release dry-run [50769119228]. Stable release publication was skipped.
- Build profile: Arduino ESP32 core 3.3.12, `min_spiffs`.
  | Target | Main Flash | Candidate Flash | Increase | Static RAM |
  |---|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,997 B | 1,324,935 B | +106,938 B (+8.78%) | 40,368 B unchanged |
  | Classic ESP32 | 1,132,084 B | 1,236,652 B | +104,568 B (+9.23%) | 49,952 B unchanged |
- Resource values are compile-time only. No runtime heap/stack/CPU measurements were made. Flash growth is material and must be observed during physical OTA tests.
- Verified complete delivery artifact: [17424821214](https://github.com/igor365days/CT/actions/runs/50769119221/artifacts/17424821214), SHA-256 `c1bf961f1f35964dc7519a1bd6be811817d9a000417b82c6e3f568421482d9e3`, expires 2027-01-04. The downloaded archive's five SHA256SUMS entries and both firmware hashes were independently recalculated and matched.
- Package: CT `1.1.0-dev`, build `3b34db26`; contains standalone ESP32-C3 and Classic ESP32 OTA application images, source archive, manifest, verification report and checksums. It is not a stable release and the BINs are not full-flash images.
- Physical OTA, locale switching and device UI verification remain outstanding. Do not merge either PR or publish a stable release without explicit user approval.
- Remaining CT localization work: older login/authentication, device identity, and Wi-Fi profile/network result/error strings. The 447-message catalog is not a claim of complete CT-wide migration.


## Localization: network save results and profile replacement — exact-head CI passed (2026-12-21)

- Implementation PR #39: [CT localization: network save results and profile replacement](https://github.com/igor365days/CT/pull/39), branch `feat/localization-network-save-results`, remains open Draft and unmerged. The PR head tested by the five workflows was `ef8a7bd0570e846f1f9314c2516ec08a70a14d93`; the GitHub-generated PR merge candidate recorded in the delivery manifest is `da8b736f2446ff8d80d5d5a943903b4a6aa17e59`.
- Catalog: **490 messages** (146 compatibility aliases + 344 stable-key entries), locales `en`, `uk`, `ru`; English remains the default/fallback.
- Added 19 stable keys for network save validation, profile replacement, external IP/port feedback, connection-result details, AP password, BSSID/channel/status and access/forwarding. Migrated the corresponding network save/profile replacement and connection-result UI strings. Native regression coverage and generated-resource parity passed.
- All exact-head CI workflows passed:
  - Localization validation #142: [50778488252](https://github.com/igor365days/CT/actions/runs/50778488252).
  - Standalone CT/native validation and delivery #249: [50778488267](https://github.com/igor365days/CT/actions/runs/50778488267).
  - CT + ScalePrinter integration #242, both targets: [50778488588](https://github.com/igor365days/CT/actions/runs/50778488588).
  - Main baseline resource audit #97, both targets: [50778488268](https://github.com/igor365days/CT/actions/runs/50778488268).
  - Release dry-run #163: [50778488247](https://github.com/igor365days/CT/actions/runs/50778488247); immutable stable publication was skipped.
- Matched profile: Arduino ESP32 core 3.3.12, `min_spiffs`. Compile-time Flash comparison against exact `main` baseline:
  | Target | Main Flash | Candidate Flash | Increase | Static RAM |
  |---|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,989 B | 1,341,875 B | +123,886 B (+10.17%) | 40,368 B, unchanged |
  | Classic ESP32 | 1,132,068 B | 1,253,272 B | +121,204 B (+10.71%) | 49,952 B, unchanged |
- Both builds fit the configured application partition. Flash growth is material. These are compile-time Flash/static-RAM figures only; no runtime heap, stack or CPU measurements were made.
- Verified complete standalone OTA delivery artifact: [17428840689](https://github.com/igor365days/CT/actions/runs/50778488267/artifacts/17428840689), ZIP SHA-256 `1da1d71ba66f559ca285b499abfb83d1ef91c505511ce77ce6d042d7ac363ca2`, expires 2027-01-04. Downloaded and independently extracted; all five SHA256SUMS entries match.
- Package identity: CT `1.1.0-dev`, build `da8b736f`, source merge commit `da8b736f2446ff8d80d5d5a943903b4a6aa17e59`. Firmware SHA-256: ESP32-C3 `64f9afe7c1dd5de99c4bce12281ec581bcade60161d3b19a2d1f870b730fe326`; Classic ESP32 `73000512231022f837f88147510313feb79cc792d43986ac5849322edd6dc706`. Images are OTA application binaries, not full-flash images.
- Physical OTA and on-device locale/UI behavior remain `not_tested`. CI does not establish physical operation. No stable release was published; PR #39 and preceding localization PRs remain unmerged without explicit approval.


## Localization: home, status and language feedback — PR #40 validated (2026-12-21)

- PR [#40](https://github.com/igor365days/CT/pull/40), branch `feat/localization-home-status-language-feedback`, remains Draft and unmerged. CI-tested branch head: `f900f9a67e1f471fdf38fb57d9cf4f9f8bc7d71a`; delivery manifest source merge commit: `b093abe986065c17153ab60343e84a3086933969`.
- Added 11 stable keys for home header/application label, language-save success/failure, board, network status labels and localized MB/KB/stack-word units. Replaced hardcoded language-dependent home UI, language-save feedback, remaining status units and network gateway/DNS/SSID/IP labels, CI Build label, and both Security return links.
- Language-save failure is rendered after restoring the previous locale; success feedback uses the newly selected locale. Authentication, locale persistence and redirect behavior were not changed.
- Catalog: **501 messages = 146 compatibility aliases + 355 stable-key entries**, all translated in `en`, `uk`, `ru`; English remains default/fallback. C++/PROGMEM and browser JS catalogs regenerated. Localization validation includes regression coverage for the new keys and targeted hardcoded-string removal. Main sketch scan found no remaining non-comment Cyrillic UI literals.
- Exact CI-tested branch head `f900f9a...` — all PASS:
  - Localization validation #147: [50792450421](https://github.com/igor365days/CT/actions/runs/50792450421).
  - Standalone CT/native/delivery #254: [50792450393](https://github.com/igor365days/CT/actions/runs/50792450393).
  - CT + ScalePrinter integration #247, both targets: [50792450463](https://github.com/igor365days/CT/actions/runs/50792450463).
  - Main baseline resource audit #102, both targets: [50792450422](https://github.com/igor365days/CT/actions/runs/50792450422).
  - Release dry-run #168: [50792450436](https://github.com/igor365days/CT/actions/runs/50792450436); stable publication skipped.
- Build profile: Arduino CLI 1.6.1, ESP32 Arduino core 3.3.12, `min_spiffs`. Exact `main` baseline → candidate compile-time Flash:
  | Target | Main Flash | Candidate Flash | Increase | Static RAM |
  |---|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,997 B | 1,343,933 B | +125,936 B (+10.34%) | 40,368 B, unchanged |
  | Classic ESP32 | 1,132,084 B | 1,255,356 B | +123,272 B (+10.89%) | 49,952 B, unchanged |
- Both targets fit the configured application partition. These are compile-time Flash/static-RAM figures only; no runtime heap, stack or CPU measurements.
- Verified OTA package artifact [17434188158](https://github.com/igor365days/CT/actions/runs/50792450393/artifacts/17434188158), ZIP SHA-256 `4d261b456cdf22d26a57d51902f2afad1bb83a4694bd20815e19024526b92351`, expires 2027-01-04. Downloaded and independently extracted; all five SHA256SUMS entries match.
- Package: CT `1.1.0-dev`, build `b093abe9`. Firmware SHA-256: ESP32-C3 `9aebee168c5ce8d8a5b00c3a108baa340d690aca4641fcaa8d4465c66152c1cf`; Classic ESP32 `84fa5657b0ea956e6474db4758b2e66eefc1c8cc7f3968452bda9a724438daa3`. Images are OTA application binaries, not full-flash images.
- Physical OTA and device UI/locale-switching checks remain `not_tested`. No stable release published; do not merge PR #40 or preceding localization PRs without explicit approval.


## Localization: shared live heap monitor — PR #41 validated (2026-12-21)

- PR [#41](https://github.com/igor365days/CT/pull/41), branch feat/localization-heap-monitor-labels, remains Draft and unmerged. Exact CI-tested branch head: 04ef2d67590c5ea9d5a10ea93cbab437938ce9bc; delivery manifest source merge commit: 8568305cf4c53f44bf378bc10396eab57ce70936.
- Replaced hardcoded header heap placeholder and live COMMON_UI_JS labels with stable keys for Heap, minimum, largest block, APPLICATION stack, queue overflow and localized KB units. The existing /common/heap fetch/polling cadence, data source and numeric values are unchanged; fallback text uses the active locale.
- Added 5 stable keys; catalog now **506 messages = 146 compatibility aliases + 360 stable-key entries**, complete in en, uk, ru. Generated C++/PROGMEM and browser JS resources regenerated. Native regression test covers all keys, translations and hardcoded-string removal.
- Exact-head CI — all PASS:
  - Localization validation #151: [50794270210](https://github.com/igor365days/CT/actions/runs/50794270210).
  - Standalone CT/native/delivery #258: [50794270279](https://github.com/igor365days/CT/actions/runs/50794270279).
  - CT + ScalePrinter integration #251, both targets: [50794270229](https://github.com/igor365days/CT/actions/runs/50794270229).
  - Main baseline resource audit #106, both targets: [50794270157](https://github.com/igor365days/CT/actions/runs/50794270157).
  - Release dry-run #172: [50794270867](https://github.com/igor365days/CT/actions/runs/50794270867); stable publication skipped.
- Build profile: Arduino CLI 1.6.1, ESP32 Arduino core 3.3.12, min_spiffs. Exact main baseline → candidate compile-time Flash:
  | Target | Main Flash | Candidate Flash | Increase | Static RAM |
  |---|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,989 B | 1,345,113 B | +127,124 B (+10.44%) | 40,368 B, unchanged |
  | Classic ESP32 | 1,132,068 B | 1,256,492 B | +124,424 B (+10.99%) | 49,952 B, unchanged |
- Both targets fit the configured application partition. Figures are compile-time Flash/static-RAM only; no runtime heap, stack or CPU measurements.
- Verified OTA package artifact [17435666224](https://github.com/igor365days/CT/actions/runs/50794270279/artifacts/17435666224), ZIP SHA-256 c1644b755a348dc42de306760ab2ca49f3a88f57d79df3f99300f0911ccad96c, expires 2027-01-04. Downloaded and independently extracted; all five SHA256SUMS entries match.
- Package CT 1.1.0-dev, build 8568305c. Firmware SHA-256: ESP32-C3 c1185c2c836d7d2f35fe76ac6c23004548281cb62fd6178dab6c7ea3c507eddc; Classic ESP32 75e9df44250b541396ea5826c1f3aa76a9142e90152e50fc6fef08bca26c55c. Images are OTA application binaries, not full-flash images.
- Physical OTA and live header/UI locale checks remain not_tested. No stable release published; PR #41 and preceding localization PRs remain unmerged without explicit approval.


## Localization: remaining plain-text HTTP feedback — PR #42 validated (2026-12-21)

- PR [#42](https://github.com/igor365days/CT/pull/42), branch feat/localization-plain-http-feedback, remains Draft and unmerged. Exact CI-tested branch head: ae480246eef5e04cbe4a1191915fb5d714aaf1a0; delivery manifest source merge commit: c75be665f204a89982696f56aa8a626039e52e4c.
- Migrated the remaining human-readable plain-text responses: network-save cancellation, invalid Security request and unavailable common connection settings. HTTP status codes, content types, redirects, validation and API payload contracts remain unchanged. Machine-readable JSON error values intentionally remain stable.
- Added 3 stable keys. Catalog: **509 messages = 146 compatibility aliases + 363 stable-key entries**, complete in en/uk/ru. Generated C++/PROGMEM and browser JS resources regenerated; native regression coverage verifies all translations and removal of targeted hardcoded response strings.
- Exact-head CI — all PASS:
  - Localization validation #154: [50795548353](https://github.com/igor365days/CT/actions/runs/50795548353).
  - Standalone CT/native/delivery #261: [50795548445](https://github.com/igor365days/CT/actions/runs/50795548445).
  - CT + ScalePrinter integration #254, both targets: [50795547636](https://github.com/igor365days/CT/actions/runs/50795547636).
  - Main baseline resource audit #109, both targets: [50795547235](https://github.com/igor365days/CT/actions/runs/50795547235).
  - Release dry-run #175: [50795547241](https://github.com/igor365days/CT/actions/runs/50795547241); stable publication skipped.
- Build profile: Arduino CLI 1.6.1, ESP32 Arduino core 3.3.12, min_spiffs. Exact main baseline → candidate compile-time Flash:
  | Target | Main Flash | Candidate Flash | Increase | Static RAM |
  |---|---:|---:|---:|---:|
  | ESP32-C3 | 1,217,989 B | 1,346,209 B | +128,220 B (+10.53%) | 40,368 B, unchanged |
  | Classic ESP32 | 1,132,068 B | 1,257,560 B | +125,492 B (+11.09%) | 49,952 B, unchanged |
- Both targets fit the configured application partition. Compile-time Flash/static-RAM only; no runtime heap, stack or CPU measurements.
- Verified OTA package artifact [17436260040](https://github.com/igor365days/CT/actions/runs/50795548445/artifacts/17436260040), ZIP SHA-256 4be68f0ebae857ebcaecd3e30a09620b7296fc09bb0c106024decb2d8b44964a, expires 2027-01-04. Downloaded and independently extracted; all five SHA256SUMS entries match.
- Package CT 1.1.0-dev, build c75be665. Firmware SHA-256: ESP32-C3 a0aaf0088cb977e0b8e58c822c7f8bc44752c9e77dfc8aff52064f4fa318a08f; Classic ESP32 9a8aec8b23ca9e8305592ad9a937cf000fbb4a23a28f003db57ceda920416086. Images are OTA application binaries, not full-flash images.
- Physical OTA and locale/UI checks remain not_tested. No stable release published; PR #42 and preceding localization PRs remain unmerged without explicit approval.


## Authentication redirect after protected POST — PR #43

- Root cause: an unauthenticated POST to `/language-save` was redirected to login with `/language-save` as its return target. After successful login the browser followed the target using GET, but the route accepts POST only; the request therefore fell through to 404 and the locale remained unchanged.
- Fix in PR [#43](https://github.com/igor365days/CT/pull/43), branch `fix/auth-redirect-after-language-post`: protected GET requests retain their safe return URL; protected non-GET requests return to the controller settings page (`/`) after login.
- Added a native source-regression check to `tests/native/test_localization_runtime.py`. Password/session validation, cookie semantics, locale persistence and the CT/APPLICATION boundary are unchanged.
- Exact-head validation on candidate commit `ef6a211db682dfa9d0b61961cea861279f370471` completed through validation-only PR #44: localization validation #157 PASS; standalone CT/native/delivery #264 PASS (ESP32-C3 and Classic ESP32); CT + ScalePrinter integration #257 PASS (both targets); release dry-run #178 PASS (stable publication skipped); main-baseline resource audit #112 PASS (both targets).
- Delivery artifacts from run #50806965563: complete package artifact `17439957939`; ESP32-C3 OTA build artifact `17440552892`; Classic ESP32 OTA build artifact `17439577786`. Artifacts expire 2027-01-04. Physical OTA and UI locale verification remain outstanding.
- PR #43 is Draft; PR #44 is validation-only. Neither is merged. Do not merge without explicit user approval.


## Web session idle timeout — implementation candidate

- Introduced a server-enforced 30-minute inactivity timeout for the web-admin session. Successful login starts the deadline; explicit browser activity reports and authenticated interactive protected requests refresh it. Known background diagnostics, APPLICATION action-status polling and OTA/restart recovery probes are excluded. Elapsed-time comparison is wrap-safe across `millis()` rollover.
- The shared browser script reports actual user input/navigation activity (pointer, keyboard, touch, form input/change/submit and scroll), throttled to at most one request per minute. No periodic keepalive timer is used.
- Diagnostic heap reads, APPLICATION action-status polling, and OTA/restart recovery probes do not extend the session. The existing one-time heap display request therefore cannot keep an unattended session alive.
- The activity endpoint returns HTTP 401 for an expired session; the browser then navigates to login while preserving the current safe GET page. Background requests do not refresh the deadline; activity reports use fetch keepalive so normal form navigation does not discard the report. Protected POST recovery retains the previously validated safe-GET redirect behavior.
- The session token remains boot-scoped: controller restart invalidates existing sessions. No password, NVS, locale persistence, or APPLICATION API changes.
- Implementation branch: `feat/web-session-idle-timeout`, based on the completed localization/authentication candidate. Native source-regression coverage added to `tests/native/test_localization_runtime.py`.
- Exact-head validation completed for PR #46 merge commit `84a46ff8a402304e19eaa31b9a2719790fab5eb6` (implementation branch head `09e1f1368e436b63e5787d206b8d98ba72b49172`): localization validation #163 PASS; native CT tests PASS; standalone CT builds and delivery #272 PASS for ESP32-C3 and Classic ESP32; CT + ScalePrinter integration #266 PASS on both targets; main-baseline resource audit #117 PASS on both targets; release workflow #184 PASS with stable publication skipped. PR #45 remains Draft; PR #46 remains validation-only. Neither was merged.
- Build toolchain: Arduino CLI 1.6.1, ESP32 Arduino core 3.3.12, `min_spiffs`. Build Flash/static RAM: ESP32-C3 main baseline 1,217,981 B → candidate 1,347,763 B (+129,782 B / +10.66%); static RAM 40,368 B → 40,376 B (+8 B). Classic ESP32 main baseline 1,132,068 B → candidate 1,259,096 B (+127,028 B / +11.22%); static RAM 49,952 B → 49,960 B (+8 B). Both targets fit the application partition. These are compile-time metrics, not runtime heap/stack/CPU measurements.
- Verified development OTA delivery from CI run #272, artifact `17444031493`, source/build commit `84a46ff8`: C3 BIN 1,347,920 B, SHA-256 `bfaa62c2f10c353a0959d1f82508533024ef6ea556ce49f02e1103d3962aee8e`; Classic BIN 1,259,248 B, SHA-256 `f0b73a2c444fec241d4a16ae472220df4fb4d77d5533677207fb03861a02c9d4`. All five entries in `SHA256SUMS.txt` independently recalculated and matched. Images are OTA application binaries, not full-flash images. Physical OTA and session-expiry testing remain not tested.
- The 30-minute period is a compile-time CT policy constant for this first implementation, not yet a user-configurable setting.
