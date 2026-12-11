# CT — current status

Last updated: 2026-12-11. GitHub is the source of truth.

## Repository and product

- Repository: `igor365days/CT`
- Primary branch: `main`
- Current main HEAD before this final status correction: `c01869b3f946a19cb904e51614e9a14aa25a0c00` (merge commit for PR #14).
- PR #1 (ecosystem operating model): merged.
- PR #2 (CT / APPLICATION web boundary): merged.
- PR #3 (standalone CT platform baseline): merged as `714647c43c1a9ede7d56c77e28bc8095577f4c03`.
- PR #4 (standalone CT release pipeline): merged as `0e95d6bdb0140da6712e95dbabd75f0ddfac1c10`.
- PR #6 (initial CT release policy): merged; superseded and synchronized by PR #11.
- PR #9 (standalone APPLICATION lifecycle): merged as `c3cdce10192fb3426023c5761385f1103ef33388`.
- PR #10 (Git PR / merge / rollback workflow): merged as `95a337dab58b8873c182ef68f411427011fb32ca`.
- PR #11 (CT release policy and CI-only stable release gate): merged as `fa788228b3aa6a71bbba6de090d90feefabdc34c`.
- PR #12 (remove application-specific CT details and strengthen boundary guard): merged as `f4885b29df6c967af1121e89b58c4e94756ebe33`.
- PR #13 (refresh CT status after PR #12 and prepare v1.0.0): merged as `e6f529ada0db48de439af212fe5859870fff8218`.
- PR #14 (finalize CT status and v1.0.0 release candidate record): merged as `c01869b3f946a19cb904e51614e9a14aa25a0c00`.

The primary firmware product is standalone CT. It does not include a concrete APPLICATION and does not require APPLICATION sources.

## Platform boundary

- Hardware is the concrete ESP32 target and its physical resources.
- CT (COMMON) owns controller lifecycle, configuration and storage, networking, HTTP server and authentication, transport services, OTA, diagnostics, and public APPLICATION APIs.
- APPLICATION owns product-specific behavior in its own repository and uses CT through the public API.
- Standalone binding sets `CT_HAS_APPLICATION=0`; concrete APPLICATION bindings retain the default `CT_HAS_APPLICATION=1`.
- The lifecycle model includes terminal `NOT_SELECTED` state for the no-APPLICATION composition.
- In standalone mode CT skips APPLICATION configuration loading, lifecycle queue and worker startup, and APPLICATION lifecycle report/task-exit/heartbeat processing.
- With a concrete APPLICATION, the existing APPLICATION runtime path remains enabled.
- One APPLICATION worker is supported by the current composition. A multi-application dispatcher is not implemented.

## Standalone firmware

- Source: `projects/ct_transition_v0_1/`
- Generic no-APPLICATION binding: `ct_application_binding.h`
- Boundary regression check: `scripts/check_standalone_ct.sh`
- Supported targets: ESP32-C3 and Classic ESP32.
- Build profile: Espressif Arduino core `3.3.12`, partition `min_spiffs`.
- The platform CI runs native CT tests, the targeted source-boundary guard, and standalone firmware compilation for both targets.
- PR #12 made the TCP service documentation generic, renamed the CT development-principles documents, neutralized a native file-storage test fixture, and expanded the source-boundary guard across firmware source, native tests, and CT-only workflows. It did not change firmware runtime behavior or the public API.
- PR #13 and PR #14 changed only `docs/STATUS.md`.
- The temporary `scaleprinter-integration.yml` workflow remains an external compatibility check only; it is not part of the standalone CT product or release.

## Release policy and pipeline

The governing policy is in [RELEASING.md](RELEASING.md).

- Versioning: Semantic Versioning `MAJOR.MINOR.PATCH`, shared by ESP32-C3 and Classic ESP32.
- Development builds are identified by commit SHA and CI run, not by stable version tags.
- Stable tags use immutable `vMAJOR.MINOR.PATCH` names.
- Successful CI on the exact tagged commit is the stable-release gate. Physical hardware tests are separate and do not block stable publication.
- The tag-triggered workflow is `.github/workflows/ct-release.yml`. It accepts stable SemVer tags, runs native tests and the standalone boundary check, builds standalone firmware for both targets using Arduino ESP32 core `3.3.12` and `min_spiffs`, generates build metadata and SHA-256 checksums, and publishes the four defined release assets.
- The workflow configuration has been inspected. Its first tag-triggered execution and publication have not yet been exercised; the v1.0.0 run will be the first end-to-end validation of packaging and GitHub Release publication.
- The release metadata marks physical hardware tests as `not_performed` unless separate evidence is available.

## CI and verification evidence

### PR #12 final merge commit

- Main commit: `f4885b29df6c967af1121e89b58c4e94756ebe33`.
- CT platform validation [run 48752997531](https://github.com/igor365days/CT/actions/runs/48752997531), workflow run #40, event `push` on `main`: **success** on the exact merge commit.
- The run completed all three jobs successfully:
  - native-tests: native lifecycle and service contract tests passed;
  - firmware / ESP32-C3: standalone boundary check and firmware compilation passed;
  - firmware / Classic ESP32: standalone boundary check and firmware compilation passed.
- CT + APPLICATION integration [run 48742528781](https://github.com/igor365days/CT/actions/runs/48742528781), PR run #34 on PR head `2e5b3386f35d3455729a7822cd674b719424372f`: **success**, including both target integration builds. This integration run is evidence for the PR head, not a post-merge run on the merge commit.

### PR #13 documentation validation

- PR #13 head: `1a1090052e9e0bc8d460a55e8056ae040285c96a`.
- Platform validation [run 48754510862](https://github.com/igor365days/CT/actions/runs/48754510862): **success**; native tests and standalone ESP32-C3 / Classic ESP32 builds passed.
- CT + APPLICATION integration [run 48754511161](https://github.com/igor365days/CT/actions/runs/48754511161): **success** for both target integration builds.
- PR #13 was documentation-only. Its merge commit `e6f529ada0db48de439af212fe5859870fff8218` has the same Git tree `e561734d718c97c2a887bcbccba594218a7affb8` as the CI-tested PR head. The workflow runs were reported on the PR head SHA, not on the merge commit SHA.

### Earlier platform evidence

- PR #11 release-policy synchronization: platform run [48741270803](https://github.com/igor365days/CT/actions/runs/48741270803) and integration run [48741270791](https://github.com/igor365days/CT/actions/runs/48741270791) passed.
- PR #9 post-merge main validation: platform run [48742136500](https://github.com/igor365days/CT/actions/runs/48742136500) and integration run [48742136539](https://github.com/igor365days/CT/actions/runs/48742136539) passed on main HEAD `c3cdce10192fb3426023c5761385f1103ef33388`.
- CI evidence establishes native-test and compile outcomes for the recorded commits, toolchain, targets, and partition profile. It does not establish physical operation or runtime resource margins.

## Release state and v1.0.0 preparation

- Intended first stable release: `v1.0.0`.
- Proposed release source: the merge commit of PR #15, which will contain this final status correction. Its exact SHA will be presented for explicit release approval after PR #15 is merged.
- PR #13 and PR #14 were documentation-only. Their platform and integration CI passed on the PR heads; each merge commit retained the tested tree. The release workflow will perform the mandatory native tests, boundary check, and builds on both targets against the exact approved PR #15 merge commit.
- No `v1.0.0` tag or GitHub Release exists.
- The exact source commit must be explicitly approved before creating the immutable `v1.0.0` tag.
- After tagging, verify the tag points to the approved commit, the release workflow succeeds, all four expected assets are published, and SHA-256 checksums match independently.
- Physical hardware validation remains separate and must be recorded per target. The release must not be described as hardware-validated based on CI.

## Open work

- Complete the first stable release procedure for `v1.0.0` after explicit approval of the exact PR #15 merge commit.
- Execute and record physical tests separately on ESP32-C3 and Classic ESP32.
- Move the temporary CT-side external-APPLICATION integration check to a generic integration workflow in the APPLICATION repository; retire the temporary CT workflow only after the replacement passes for both targets.
- Continue CT platform development in separate, scoped changes after the first stable baseline is documented and published.

## Resource and verification limits

- Previously recorded Flash/global RAM figures are compile-time measurements only.
- No runtime free-heap, minimum-free-heap, largest-free-block, stack high-water, or CPU measurements are claimed here.
- No physical hardware test results are claimed here.
