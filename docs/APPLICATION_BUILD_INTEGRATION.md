# APPLICATION build integration guide

## Purpose and scope

This document is the reusable integration procedure for every APPLICATION that is built on CT. Use it when adding a new APPLICATION or adapting an existing one.

The guide describes a build-time integration contract. It does not move application behavior into CT and does not create a runtime application registry.

The repository boundary remains:

- CT repository: igor365days/CT; owns the controller platform, system services, public APIs, and the system /status page.
- APPLICATION repository: owns application behavior, application versioning, application-specific configuration and UI.
- Hardware targets currently supported by the CT integration profile: ESP32-C3 and Classic ESP32.

The standalone CT product remains independent of all APPLICATION repositories. APPLICATION sources must not be copied into the CT product or made a dependency of the standalone CT build.

## Required CT contract

The CT side of the compile-time metadata contract is documented in [BUILD_METADATA.md](BUILD_METADATA.md). The implementation was merged by [CT PR #18](https://github.com/igor365days/CT/pull/18) at commit `1405cfc1d135c4bfc281f1be7341e66b5e9f4db3`.

**Dependency gate:** PR #18 is merged into CT main at commit 1405cfc1d135c4bfc281f1be7341e66b5e9f4db3. An APPLICATION integration build must pin an immutable CT commit containing this contract (prefer the approved exact commit SHA); do not rely on a moving branch name as the only dependency identifier. Older CT v1.0.0 at a3d1a04750645f57495f899e94c1abcf6bb525f2 does not contain the APPLICATION metadata contract and must not be described as rendering APPLICATION identity.

The APPLICATION integration must pass these optional macros to the staged CT build:

| Macro | Value supplied by APPLICATION integration |
|---|---|
| CT_APP_BUILD_NAME | Stable human-readable APPLICATION name |
| CT_APP_BUILD_VERSION | APPLICATION version from its own version source |
| CT_APP_BUILD_COMMIT | Exact checked-out APPLICATION commit SHA |
| CT_APP_BUILD_BRANCH | Source branch/ref when known |
| CT_APP_BUILD_PR | APPLICATION PR number for PR builds; otherwise empty |
| CT_APP_BUILD_RUN | CI run/build number |
| CT_APP_BUILD_TYPE | Documented value such as integration, pull_request, or release |

CT identity remains separate and must continue to come from CT_BUILD_*. Never place APPLICATION values into CT identity fields, or substitute the CT commit/branch for missing APPLICATION metadata.

Use the exact field limits enforced by the CT contract: name 64 characters, version 32, commit 40, branch 96, PR 12, run 16, and build type 24. Empty or unknown values remain empty; do not invent values or silently truncate them.

## Source pinning and provenance

Every reproducible integration build must identify both source repositories:

1. CT repository URL, requested ref, and exact resolved 40-character commit SHA.
2. APPLICATION repository URL, requested ref, and exact resolved 40-character commit SHA.

The checked-out commit is authoritative. A branch name or tag is descriptive metadata, not a substitute for the resolved SHA. For pull requests, record the source/head ref and PR number from the CI event. For non-PR builds, leave PR empty. If branch information is unavailable (for example, a detached checkout with no reliable event ref), leave it empty.

The build must fail early if either resolved SHA is missing or is not a full 40-character hexadecimal commit ID. Do not use a moving branch name as the only dependency pin in a reproducibility record.

## Generated CT metadata header

Generate ct_build_info.h in the temporary/staged CT sketch used by the integration build. Do not edit or commit CT's source header from the APPLICATION repository, and do not overwrite CT-owned CT_BUILD_* definitions.

The generated header must:

- preserve the CT build metadata definitions already required by the selected CT revision;
- define the seven CT_APP_BUILD_* values;
- use valid C string literals;
- escape backslashes and double quotes;
- encode or reject control characters safely;
- validate field lengths against the limits above and fail rather than truncate;
- use empty strings for unavailable optional fields;
- be generated from the exact checked-out refs used by that job.

Do not interpolate untrusted metadata directly into C source. Prefer a small deterministic generator with unit tests for quotes, backslashes, control characters, empty values, maximum lengths, over-limit rejection, and non-ASCII input policy. The generator must not require a GitHub API or network access.

The generated header is a build artifact. Keep it outside the APPLICATION source tree or in an ignored staging directory so it is not accidentally committed.

## CI workflow requirements

The APPLICATION repository owns its integration workflow. The workflow should:

1. Check out the APPLICATION at the exact event SHA.
2. Check out CT at a pinned ref/SHA and record the resolved SHA.
3. Stage the CT sketch and the selected APPLICATION binding using the existing documented integration method for the pinned CT revision.
4. Generate the metadata header from the two checked-out repositories and CI event context.
5. Build both supported targets: ESP32-C3 and Classic ESP32, using the toolchain/core and partition profile required by the pinned CT revision.
6. Run the APPLICATION's relevant native tests and any CT contract tests required by the integration.
7. Publish a machine-readable build manifest and retain it with the CI artifacts.
8. Fail the job if required provenance, metadata validation, or either target build fails.

Keep CT platform validation separate from APPLICATION integration validation. A successful CT-only build does not prove that a concrete APPLICATION composition builds; an integration build does not make APPLICATION part of the standalone CT product.

For local development, the same staging/build procedure and metadata generator must work without GitHub Actions, GitHub API access, or network lookups for metadata. Developers may supply optional CI-only fields as empty values. Git itself may be used to resolve locally available commits, but it must not be a mandatory dependency for a source archive build if the project supports such builds.

## Build manifest

Publish a JSON manifest with each CI integration build. It must identify the actual inputs and outcomes, not merely the requested refs. Include at least:

- schema/version identifier for the manifest;
- UTC build timestamp;
- build type and CI provider/workflow/run identifier;
- APPLICATION repository URL, requested ref, resolved full commit SHA, branch when known, PR number when applicable, name, and version;
- CT repository URL, requested ref, resolved full commit SHA, branch when known, and PR number when applicable;
- toolchain/build system versions, Arduino-ESP32 core version, board/target, and partition profile;
- per-target build result and produced firmware artifact name;
- generated metadata header values (or a safe normalized representation);
- artifact SHA-256 and byte size when an artifact was produced.

For a workflow building both targets, use one manifest with a separate result/artifact entry for each target, or one target-specific manifest per artifact. Do not report a target as successful unless its build completed successfully. Do not describe CI compilation as physical hardware validation.

Retain the manifest and firmware artifacts as CI artifacts with a retention period appropriate to the project's release policy. A stable release manifest must be tied to the immutable source commits used for that release.

## Validation and acceptance criteria

An APPLICATION integration change is ready for review only when all applicable checks pass:

- Metadata generator tests cover escaping, empty/default values, boundary lengths, invalid values, and deterministic output.
- The generated header compiles with the pinned CT revision.
- The integration compile has no `-Wmultichar` or `-Wtype-limits` warnings in CT's `CT_APP_BUILD_*[0]` empty-string checks; these checks must compare with the C null character literal ` '\0'`. A successful compile with those warnings is not proof that `/status` renders empty optional fields correctly. The regression check is proposed in CT PR #19 and will be part of the main platform/release workflows after that PR is merged.
- CT identity and APPLICATION identity remain distinct in the generated definitions.
- The application integration compiles for ESP32-C3.
- The application integration compiles for Classic ESP32.
- Relevant native tests pass.
- The manifest records both exact source SHAs and the actual target build outcomes.
- Local build instructions work without GitHub Actions and without metadata network calls.
- No APPLICATION-specific code, UI, data, or dependencies are added to the CT standalone product.
- No claim is made about physical operation unless physical testing was actually performed and separately recorded.

The CT /status page is owned and rendered by CT. APPLICATION must not implement a competing system status page or bypass CT's public API to populate it. The metadata is compile-time identity only; it is not a runtime handshake, authentication mechanism, or proof that an APPLICATION is currently running.

## Per-APPLICATION adaptation checklist

For each new APPLICATION, adapt only the application-specific values and repository workflow:

- [ ] Set the canonical APPLICATION name.
- [ ] Identify the authoritative APPLICATION version source.
- [ ] Pin the CT dependency and document the minimum CT revision that provides the metadata contract.
- [ ] Add or reuse the deterministic metadata-header generator.
- [ ] Add generator tests and local build instructions.
- [ ] Add CI integration builds for ESP32-C3 and Classic ESP32.
- [ ] Publish the provenance manifest and firmware artifacts.
- [ ] Record exact commit SHAs, workflow runs, and validation results in the APPLICATION repository.

Do not fork or redefine the CT metadata contract for individual APPLICATIONs. If the shared contract needs to change, propose the change in the CT repository first.


## APPLICATION localization

Every APPLICATION must follow the normative [APPLICATION localization standard](APPLICATION_LOCALIZATION.md). The standard defines catalog ownership/schema, stable keys, the public C++ and browser APIs, placeholders and escaping, build-time catalog composition, CI validation, and completion criteria.

Localization is a build-time composition step. The integration workflow stages the CT catalog and only the selected APPLICATION catalog, runs CT's deterministic generator into the staged sketch, and compiles the generated C++/browser resources. Standalone CT continues to generate from the CT catalog alone and must not depend on APPLICATION repositories.

**Dependency gate:** the localization API/generator are not present in CT v1.1.0 main at `12d2b48de9e5bb0f5a0dbc01ea1cea5c0e0f90dc`. Use an exact approved CT commit that contains the complete localization contract. The validated implementation candidate is tracked by [CT PR #43](https://github.com/igor365days/CT/pull/43), with exact-candidate CI evidence in [validation PR #44](https://github.com/igor365days/CT/pull/44). Recheck current PR/main state before selecting the dependency; do not change an APPLICATION's pinned CT revision until the combined two-target build passes.
