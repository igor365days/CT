# CT firmware delivery policy

This policy defines the standard user-facing package for every completed standalone CT build. It applies to development builds and stable releases.

## Required delivery set

A completed delivery contains:

1. OTA application firmware for Classic ESP32.
2. OTA application firmware for ESP32-C3.
3. One common SOURCE ZIP for the exact CT revision used by both firmware images.
4. A build manifest.
5. SHA-256 checksums for both firmware images, the SOURCE ZIP, manifest and verification report.
6. A concise verification report and the GitHub Actions run URL.

A delivery is complete only if both targets compile, both OTA images pass validation, the source archive passes integrity/content checks, and the manifest/checksums match the actual files. A failed or missing target blocks the complete delivery.

## File names

Use the same CT version and short source SHA for all three primary files:

- CT-v<CT_VERSION>_ESP32_<BUILD_ID>.bin
- CT-v<CT_VERSION>_ESP32-C3_<BUILD_ID>.bin
- CT-v<CT_VERSION>_SOURCE_<BUILD_ID>.zip

BUILD_ID is the first eight characters of the full CT source commit SHA. The manifest records the full 40-character SHA.

The canonical product version is FIRMWARE_VERSION in projects/ct_transition_v0_1/ct_transition_v0_1.ino. Do not infer a product version from a CI run number.

- Stable builds use the exact SemVer version from an immutable matching tag vMAJOR.MINOR.PATCH.
- Development builds use the source version with the explicit -dev suffix, for example 1.0.0-dev. The short SHA remains the BUILD_ID.
- A stable tag must match the canonical source version. Never move, delete-and-recreate or reuse a published stable tag.

## OTA image requirements

The BIN must be the Arduino sketch application output (.ino.bin), not a merged/full-flash image, bootloader or partition-table image.

The package validator checks:
- exactly one .ino.bin image exists for each target;
- the ESP image magic and segment header are valid;
- the embedded chip ID matches Classic ESP32 or ESP32-C3 as appropriate;
- the build metadata identifies the expected full CT SHA, CT version, FQBN, core and partition profile;
- both target builds share the same generated CT build identity header.

The selected build profile is Espressif Arduino core 3.3.12 with partition scheme min_spiffs. CT's OTA writer uses the application update path; the delivered .ino.bin is the application image, not a merged image. Do not claim physical OTA acceptance or successful field update unless separately tested.

## SOURCE ZIP contents

One archive is shared by both targets because both images use the same CT source revision and build identity. It contains:

- the complete CT repository source tree at the exact build commit, including firmware source, tests, scripts, build workflows and relevant documentation;
- a staged standalone sketch with the generated ct_build_info.h actually used by the two builds;
- a build manifest with the full Git SHA, requested ref, branch/tag, CI run, toolchain, core, partition scheme, target FQBNs, image names, sizes and hashes, test/build outcomes and physical-test status;
- concise instructions for opening the sketch in Arduino IDE or rebuilding both targets with Arduino CLI.

The archive excludes .git, build caches and temporary artifacts. It must not contain APPLICATION source, ScalePrinter or application-specific bindings. The generated staged sketch is included separately from the original repository tree so the effective development version and exact build identity can be reproduced.

SOURCE ZIP entries use a fixed timestamp, normalized file modes and stable ordering. The packager rejects modified source files and unexpected untracked files; CI-generated `build/` and `build-src/` directories are excluded. Repeating packaging with the same source commit, target artifacts and build-identity inputs must produce the same SOURCE ZIP bytes. The external manifest retains the actual CI run timestamp and URL.

## Manifest and checksums

The external manifest records:
- CT version and development/stable channel;
- repository URL, requested ref, branch/tag, full source SHA and BUILD_ID;
- workflow name, run ID, run URL, run number and attempt;
- UTC build time;
- Arduino CLI version, Espressif Arduino core version and partition scheme;
- each target's board identifier, FQBN, build result, OTA image type, filename, byte size and SHA-256;
- SOURCE ZIP filename, byte size and SHA-256;
- native tests, standalone boundary check, both target builds and package validation;
- physical hardware validation status.

SHA256SUMS.txt is calculated from the actual generated files and includes both BINs, SOURCE ZIP, manifest and verification report. It does not checksum itself, avoiding a recursive checksum. The package job independently recalculates each listed digest before upload.

## Development and stable delivery

- Development packages are produced by the CT platform CI for main updates, pull requests and manual runs. The complete package is uploaded as a GitHub Actions artifact with a 14-day retention period.
- Stable packages are produced only by the tag-triggered CT release workflow after the exact tag passes native tests, the standalone boundary check and both target builds. The same packager is used; all package files are published as GitHub Release assets.
- Creating or publishing a stable tag is a separate approved release action. A normal development build never creates a stable release.
- GitHub Actions artifacts may require GitHub sign-in and expire after the displayed retention period. Stable GitHub Release assets remain available with the release.

## Physical validation

CI compilation and image-header validation do not prove physical operation, OTA installation, runtime resource margins or peripheral behavior. Unless separate physical test evidence is recorded, the manifest must state physical hardware status as not_tested. Physical testing remains separate from the CI-only stable release gate.
