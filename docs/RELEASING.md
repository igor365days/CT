# CT release policy

## 1. Version identity

CT is versioned independently of every APPLICATION repository. Use Semantic Versioning:

`MAJOR.MINOR.PATCH`

- **MAJOR** — an incompatible change to the public CT API, platform contract, or persisted configuration/storage contract.
- **MINOR** — backward-compatible platform functionality or public API additions.
- **PATCH** — backward-compatible fixes that do not change the public contract.

Examples:
- `1.0.0 → 1.0.1`: fix a WebServer defect without changing its contract.
- `1.0.1 → 1.1.0`: add a backward-compatible common service.
- `1.1.0 → 2.0.0`: make an incompatible public API or storage-contract change.

The version is common to all supported CT targets. ESP32-C3 and Classic ESP32 have distinct firmware assets but do not have independent version numbers. APPLICATION versions are independent.

## 2. Release channels and tags

- **Development builds** are produced by branch/PR CI and are identified by their exact commit SHA and CI run. They are not stable releases and must not be presented as production versions.
- **Release candidates** use SemVer prerelease identifiers, for example `v1.0.0-rc.1`, and are intended for evaluation before a stable release.
- **Stable releases** use immutable tags `vMAJOR.MINOR.PATCH`, for example `v1.0.0`.

A tag is created only on an approved, reviewed commit. Never move, delete-and-recreate, or reuse a published version tag. If a candidate fails, fix the source and publish a new candidate identifier (for example `rc.2`). If a stable release needs a correction, publish the next PATCH version; never replace the existing stable assets.

The current automated `CT release` workflow accepts stable tags matching `vMAJOR.MINOR.PATCH`. Development builds remain CI artifacts. RC publishing requires a separately validated workflow/policy extension; do not assume the stable workflow publishes RC tags.

## 3. Stable release gate: CI only

A stable CT release is authorized by successful automated CI for the exact tagged commit. Physical hardware testing is a separate engineering activity and is **not a prerequisite** for publishing a stable release.

The mandatory CI gate is:

1. Native CT contract tests pass.
2. Standalone CT source-boundary check passes.
3. Standalone firmware compiles for ESP32-C3.
4. Standalone firmware compiles for Classic ESP32.
5. Build outputs, source revision, toolchain, target, partition profile, sizes, and SHA-256 checksums are recorded.
6. The release contains the expected assets and their checksums verify.

Both supported target builds are mandatory for every stable release. A failure on either target blocks the release.

CI success establishes test and compilation results for the recorded toolchain and targets. It does not establish physical operation or runtime behavior.

## 4. Physical hardware validation — separate status

Physical tests are tracked independently from the stable release gate. They may be performed before or after publication and must never be implied by CI success.

When performed, record each target separately, including:
- exact CT release/tag and full source commit;
- exact board/module and test setup;
- firmware installation and boot result;
- Wi-Fi, WebServer/authentication, storage/recovery, OTA (where applicable), and attached peripheral outcomes;
- runtime free heap, minimum free heap, largest free block, stack high-water marks, and CPU observations where measurable;
- failures, logs, date, and test disposition.

Use explicit states such as `not tested`, `passed`, `failed`, or `not applicable` for each test and target. Do not label a release “hardware validated” unless the corresponding physical tests have passed. A release may remain stable while its physical-validation status is `not tested`.

## 5. Release assets

Each stable release publishes:

- `CT-X.Y.Z-ESP32-C3.bin`
- `CT-X.Y.Z-Classic-ESP32.bin`
- `CT-X.Y.Z-BUILD-METADATA.json`
- `CT-X.Y.Z-SHA256SUMS.txt`

Release notes identify the version, source commit, important changes, compatibility notes, CI run, and validation limits.

Metadata records the exact source commit, workflow run, Arduino ESP32 core, partition scheme, target identifiers, firmware sizes and SHA-256 hashes. It must state that physical tests are `not_performed` unless separate evidence is available; CI must not be represented as hardware validation.

## 6. Release procedure

1. Review changes and update relevant documentation.
2. Confirm the intended MAJOR/MINOR/PATCH increment.
3. Select and approve the exact source commit.
4. Confirm all mandatory CI checks pass for that exact commit and both targets.
5. Create the immutable stable tag `vX.Y.Z` on that commit.
6. Let the tag-triggered release workflow build and publish the two firmware images, metadata, and checksum file.
7. Verify the release points to the tagged commit, all four assets exist, and SHA-256 values match independently.
8. Record the release URL, workflow run, commit, asset sizes/hashes, and separate physical-validation status in `docs/STATUS.md`.

Do not create a stable tag while CI is failing, incomplete, or tied to a different commit.

## 7. Product boundary and dependencies

CT releases contain standalone CT only. They do not include or depend on APPLICATION source. APPLICATION repositories consume a published CT version or exact commit and retain their own versioning and integration validation.

## 8. Verification limits

Native tests, source-boundary checks, and firmware compilation are CI evidence. Physical tests and runtime measurements are separate evidence. Neither category may be substituted for the other.
