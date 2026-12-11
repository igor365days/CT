# CT — current status

Last updated: 2026-12-11. GitHub is the source of truth.

## Repository and product

- Repository: `igor365days/CT`
- Primary branch: `main`
- Current main HEAD: `c3cdce10192fb3426023c5761385f1103ef33388`.
- PR #1 (ecosystem operating model): merged.
- PR #2 (CT / APPLICATION web boundary): merged.
- PR #3 (standalone CT platform baseline): merged as `714647c43c1a9ede7d56c77e28bc8095577f4c03`.
- PR #4 (standalone CT release pipeline): merged as `0e95d6bdb0140da6712e95dbabd75f0ddfac1c10`.
- PR #10 (Git PR / merge / rollback workflow): merged as `95a337dab58b8873c182ef68f411427011fb32ca`.
- PR #9 (standalone APPLICATION lifecycle): merged as `c3cdce10192fb3426023c5761385f1103ef33388`.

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

## Release policy

The governing rules are in [RELEASING.md](RELEASING.md).

- Versioning: Semantic Versioning `MAJOR.MINOR.PATCH`, shared by all supported targets.
- Development builds are identified by commit SHA and CI run, not by stable version tags.
- RC versions use SemVer prerelease identifiers (for example `v1.0.0-rc.1`); the current stable release workflow does not publish RCs.
- Stable release tags are immutable and are created only on an approved commit after mandatory CI passes for both targets.
- **Physical hardware tests are separate from the stable release gate.** A successful CI run is sufficient for the release gate; physical testing can be recorded independently before or after publication.
- Never describe a release as hardware-validated without separate successful hardware-test evidence.

## CI and verification limits

Latest relevant PR CI evidence:
- PR #10 platform validation [run 48739807501](https://github.com/igor365days/CT/actions/runs/48739807501): native tests, standalone boundary check and ESP32-C3 / Classic ESP32 firmware compilation passed.
- PR #10 integration [run 48739807537](https://github.com/igor365days/CT/actions/runs/48739807537): CT + ScalePrinter compilation passed for both targets.
- PR #9 platform validation [run 48567774386](https://github.com/igor365days/CT/actions/runs/48567774386): native tests, standalone boundary check and ESP32-C3 / Classic ESP32 firmware compilation passed for the lifecycle code head.
- PR #9 integration [run 48567774609](https://github.com/igor365days/CT/actions/runs/48567774609): CT + ScalePrinter compilation passed for both targets.
- PR #11 release-policy synchronization [run 48741270803](https://github.com/igor365days/CT/actions/runs/48741270803): native tests, standalone boundary check and standalone firmware compilation passed for both targets.
- PR #11 integration [run 48741270791](https://github.com/igor365days/CT/actions/runs/48741270791): CT + ScalePrinter compilation passed for both targets.
- Post-merge validation on current main HEAD `c3cdce10192fb3426023c5761385f1103ef33388`: [platform run 48742136500](https://github.com/igor365days/CT/actions/runs/48742136500) and [integration run 48742136539](https://github.com/igor365days/CT/actions/runs/48742136539) both completed successfully, including native tests, standalone boundary check, and both target builds.

The PR #9 CI ran on code head `4cf74a217b8d6ee0610cc35fdcc279604f842cfe`; its subsequent synchronization commit only merged the current-main documentation file and did not change firmware source. The final merge commit is `c3cdce10192fb3426023c5761385f1103ef33388`, and post-merge platform/integration CI passed on that exact main HEAD. These CI results do not represent physical testing or runtime resource measurements.

The CT + ScalePrinter workflow is a temporary compatibility check only; it is not part of the standalone CT product or release. Keep it until a generic integration workflow exists in the APPLICATION repository and passes for both targets.

CI does not establish physical hardware behavior or runtime heap/stack margins. Physical Wi-Fi recovery, WebServer/authentication, storage recovery, OTA behavior, peripherals, runtime Heap/Stack and CPU tests remain separately tracked.

Previously recorded Flash/global RAM figures are compile-time measurements only. No runtime resource measurements are claimed here.

## Release state

- First intended stable version: `v1.0.0`.
- GitHub Release and stable tag: not verified as published.
- Physical hardware validation: separate activity; status must be recorded per target and does not block stable publication.

## Open work

- PR #11: release policy and CI-only stable release gate; open and being synchronized with the current main.
- PR #6: original release-policy PR; remains open pending replacement by PR #11.
- Complete the audit and remove any remaining APPLICATION-specific dependency from CT source/build/test configuration.
- Strengthen `scripts/check_standalone_ct.sh` to cover all relevant source/configuration files and missing forbidden identifiers.
- Keep the temporary CT + ScalePrinter integration workflow until the APPLICATION repository has a generic integration workflow passing for both targets.
