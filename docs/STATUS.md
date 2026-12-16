# CT — current status

Last updated: 2026-12-16. GitHub is the source of truth.

## Repository and product

- Repository: igor365days/CT
- Primary branch: main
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
- PR #19 (correct APPLICATION metadata empty-string checks): merged as d761928fcf34a5f73fd15de9539a8760915d07f1. The six comparisons now use the C null character literal `\\0`; native CI also checks the source expressions.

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

### PR #19 — APPLICATION metadata empty-string checks

- PR #19 is merged into main at `d761928fcf34a5f73fd15de9539a8760915d07f1`.
- Six APPLICATION metadata empty-string comparisons use the C null character literal `\\0`, not the multi-character literal `\\\\0`.
- `tests/native/run_ct_application_build_info_tests.sh` checks all six source expressions and rejects the invalid multi-character form.
- Exact-main platform run 49806465350 passed native tests and standalone ESP32-C3 / Classic ESP32 builds. Exact-main CT + APPLICATION integration run 49806465267 passed both target builds.
- The PR #19 defect is closed; it is no longer open work.

### PR #20 — CT source branch display fallback

- PR #20: https://github.com/igor365days/CT/pull/20
- Purpose: keep the CT source-branch row visible when `CT_BUILD_BRANCH` is empty, with the explicit display value `не указана (сборка по SHA)`. Non-empty branch values are unchanged; commit SHA, build run, build stage, and APPLICATION identity remain separate.
- Current head before this validation update: `eacc7bd70727530e49e3c860053959f5521ae6a0`; the branch is synchronized with main at `d761928fcf34a5f73fd15de9539a8760915d07f1` (7 commits ahead, 0 behind).
- Exact-head platform run 49809871421 failed only in the new native metadata script because its source scan used the wrong escaped representation for the C null character literal. Both standalone target compile jobs passed. Integration run 49809871571 passed both target builds.
- The native-script correction and this status update are pending in PR #20. CI must be rerun on the resulting exact head before the PR is ready.
- No physical validation of the PR #20 firmware is recorded yet.

### PR #18 — generic APPLICATION build identity

- PR #18: https://github.com/igor365days/CT/pull/18
- Merge commit on CT main: 1405cfc1d135c4bfc281f1be7341e66b5e9f4db3.
- The optional CT_APP_BUILD_* contract and CT-owned /status rendering are included in main.
- The seven APPLICATION fields remain separate from CT_BUILD_* identity. Standalone CT uses safe empty defaults.
- Reusable integration procedure: docs/APPLICATION_BUILD_INTEGRATION.md; concise contract: docs/BUILD_METADATA.md.
- ScalePrinter integration is validated separately by the APPLICATION repository's exact-HEAD CI and delivery package; CT's standalone release pipeline does not depend on ScalePrinter.
- **Open defect found in integration CI:** in `projects/ct_transition_v0_1/ct_transition_v0_1.ino` at lines 4459–4478, six empty-string checks compare against the multi-character literal `'\\0'` instead of the null character ` '\0'`. GCC reports `-Wmultichar` and always-true/false `-Wtype-limits`; the `/status` APPLICATION block can therefore render empty optional fields incorrectly. This is CT-owned rendering logic. CT PR #19 (head b942f2505df76ecc499591857d2c7bb0a5cd2851) corrects the six literals and adds a source-level regression check. Native tests, standalone builds for both targets, and CT + ScalePrinter integration builds pass on that PR head without these warnings. The fix is not part of main until PR #19 is merged.

## Release state — v1.0.0

- Stable release v1.0.0 is published at https://github.com/igor365days/CT/releases/tag/v1.0.0.
- Tag v1.0.0 points to the approved source commit a3d1a04750645f57495f899e94c1abcf6bb525f2.
- Release workflow run 48764864466 completed with success. Native CT contract tests, standalone boundary validation, ESP32-C3 build, Classic ESP32 build, metadata/checksum generation, and GitHub Release publication all passed.
- All four expected assets are published: ESP32-C3 firmware, Classic ESP32 firmware, build metadata, and SHA-256 checksum file. GitHub reports uploaded asset digests; independent download-and-recompute verification is not recorded here.
- Physical hardware validation is recorded separately below. CI success and release publication are not evidence of physical hardware operation.

## Open work

- APPLICATION repositories should adopt docs/APPLICATION_BUILD_INTEGRATION.md and pin a CT commit containing the merged metadata contract.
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
