# CT release policy

## 1. Version identity

CT is versioned independently of every APPLICATION repository. Use Semantic Versioning:

MAJOR.MINOR.PATCH

- MAJOR — an incompatible change to the public CT API, platform contract, or persisted configuration/storage contract.
- MINOR — backward-compatible platform functionality or public API additions.
- PATCH — backward-compatible fixes that do not change the public contract.

The canonical CT product version is FIRMWARE_VERSION in projects/ct_transition_v0_1/ct_transition_v0_1.ino. Stable tags must match this value. The version is common to ESP32-C3 and Classic ESP32; the boards do not have independent version numbers. APPLICATION versions are independent.

## 2. Release channels and tags

- Development builds are identified by the full source commit SHA and CI run. Their displayed/package version is the canonical source version with -dev appended; they are not stable releases.
- Release candidates, if introduced, use SemVer prerelease identifiers such as v1.1.0-rc.1 and require a separately approved workflow/policy extension.
- Stable releases use immutable tags vMAJOR.MINOR.PATCH.

A tag is created only on an approved, reviewed commit. Never move, delete-and-recreate, or reuse a published version tag. If a candidate fails, fix the source and publish a new candidate identifier. If a stable release needs a correction, publish the next PATCH version; never replace existing stable assets.

The repository must also protect the `v*` tag namespace with a GitHub tag ruleset that blocks tag updates and deletion for release maintainers. The release workflow serializes runs per tag, rejects a tag that has a prior release, and checks retained workflow history for a previous run of the same tag against a different commit. The workflow check is an additional safeguard; repository tag protection is the control that prevents ref movement itself.

## 3. Stable release gate: CI only

A stable CT release is authorized by successful automated CI for the exact tagged commit. Physical hardware testing is a separate engineering activity and is not a prerequisite for publishing a stable release.

The mandatory CI gate is:

1. Native CT contract tests pass.
2. Standalone CT source-boundary check passes.
3. Standalone firmware compiles for ESP32-C3.
4. Standalone firmware compiles for Classic ESP32.
5. Both application OTA images pass target/header validation.
6. The common source ZIP, manifest and checksums are generated and independently verified.
7. All required release assets are published from that exact commit.

Both target builds are mandatory. A failure on either target blocks the release.

CI success establishes test, compilation and package-validation results for the recorded toolchain and targets. It does not establish physical operation or runtime behavior.

## 4. Physical hardware validation — separate status

Physical tests are tracked independently from the stable release gate. They may be performed before or after publication and must never be implied by CI success.

When performed, record each target separately, including:
- exact CT release/tag and full source commit;
- exact board/module and test setup;
- firmware installation and boot result;
- Wi-Fi, WebServer/authentication, storage/recovery, OTA (where applicable), and attached peripheral outcomes;
- runtime free heap, minimum free heap, largest free block, stack high-water marks, and CPU observations where measurable;
- failures, logs, date, and test disposition.

Use explicit states such as not_tested, passed, failed, or not_applicable for each test and target. A release may remain stable while its physical-validation status is not_tested.

## 5. Delivery assets

Every completed delivery uses the common CT package format:

- CT-v<CT_VERSION>_ESP32_<BUILD_ID>.bin — Classic ESP32 OTA application image.
- CT-v<CT_VERSION>_ESP32-C3_<BUILD_ID>.bin — ESP32-C3 OTA application image.
- CT-v<CT_VERSION>_SOURCE_<BUILD_ID>.zip — one source archive for the exact common CT revision.
- CT-v<CT_VERSION>_BUILD-MANIFEST_<BUILD_ID>.json.
- SHA256SUMS.txt.
- CT-v<CT_VERSION>_VERIFICATION_<BUILD_ID>.md.

The manifest records the full source SHA, CI run, toolchain, partition profile, both targets, artifact sizes and hashes, native tests, source-boundary check and physical-validation status. SHA256SUMS.txt contains hashes computed from the actual delivered files, excluding itself.

The development workflow uploads one complete package as a GitHub Actions artifact (14-day retention). The stable tag-triggered workflow publishes the same package as GitHub Release assets. The CI run URL and any authentication/expiration requirements must be stated in the handoff.

## Stable package dry-run

Pull requests targeting `main` automatically run the stable-package dry-run. Manual dispatch of `ct-release.yml` with `dry_run=true` is also available for package validation without publishing. Dry-run never creates/moves a tag or publishes a GitHub Release.

For a real stable release, use the normal tag-triggered path described below. Do not use a release-specific helper workflow or manually dispatch `ct-release.yml` with `dry_run=false`; the stable publication path is triggered by pushing the approved immutable tag.


## 6. Standard stable release procedure

The standard path is deliberately short: merge the release preparation PR, create one immutable version tag on the approved merge commit, then let the tag-triggered workflow build and publish everything automatically.

1. **Prepare the release PR.** Update the canonical `FIRMWARE_VERSION` in `projects/ct_transition_v0_1/ct_transition_v0_1.ino`, update only relevant release documentation/STATUS, and review the change. Do not create a tag yet.
2. **Wait for PR CI.** Require native tests, standalone boundary validation, ESP32-C3 and Classic ESP32 builds, and package dry-run validation to pass. Integration checks may run as compatibility evidence but do not add APPLICATION to the CT release.
3. **Approve and merge the PR.** The resulting merge commit on `main` is the release source commit. Confirm `main` contains the intended version and CI is green for the merged commit.
4. **Create the tag once.** In GitHub, create `vX.Y.Z` pointing directly to that exact approved merge commit. The tag must equal the canonical source version. Never move or recreate a published tag.
5. **Automatic publication.** Pushing the tag triggers `.github/workflows/ct-release.yml`. It checks tag/version/commit identity, runs native tests and both standalone firmware builds, validates the OTA images, packages SOURCE ZIP, manifest, checksums and verification report, then publishes the GitHub Release. No separate helper workflow or second dispatch is needed.
6. **Verify and record.** Confirm the workflow completed successfully, the GitHub Release exists for the same tag/commit, and all six delivery assets are present. Record the release URL, workflow run, commit and asset inventory in `docs/STATUS.md`.
7. **Physical tests remain separate.** The CI-only stable release gate does not wait for hardware testing. Record physical validation separately, with explicit per-board status.

### Tag creation safety

- Create a tag only after PR merge and successful CI on the exact merge commit.
- If a tag already exists, verify it points directly to the intended commit. Do not try to create it again, move it, or delete/recreate it.
- If the tag points elsewhere or a release already exists, stop. Correct the process by preparing a new PATCH version; do not overwrite published assets.
- Do not use the temporary `Publish CT 1.1.0 tag` helper for future releases. It was a one-time recovery mechanism for v1.1.0 only.


## 7. Product boundary and dependencies

CT releases contain standalone CT only. They do not include or depend on APPLICATION source. APPLICATION repositories consume a published CT version or exact commit and retain their own versioning and integration validation.

## 8. Verification limits

Native tests, source-boundary checks, firmware compilation and package integrity checks are CI evidence. Physical tests and runtime measurements are separate evidence. Neither category may be substituted for the other.
