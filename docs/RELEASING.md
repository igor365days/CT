# CT release process

## Versioning

CT uses Semantic Versioning independently of every APPLICATION repository.

- `MAJOR` — an incompatible change to the public CT API or platform contract.
- `MINOR` — backward-compatible platform functionality.
- `PATCH` — backward-compatible fixes.

Stable releases use tags in the form `vMAJOR.MINOR.PATCH`, for example `v1.0.0`. The first stable CT platform baseline is intended to be `v1.0.0`.

## Release ownership and contents

Releases are created only from this CT repository. A CT release contains standalone CT firmware and does not include, build, or depend on any APPLICATION source.

The tag-triggered **CT release** workflow:

1. Checks out the exact commit referenced by the version tag.
2. Checks the standalone CT source boundary.
3. Runs the native CT contract tests.
4. Compiles standalone firmware for ESP32-C3 and Classic ESP32 using Espressif Arduino core `3.3.12` and `min_spiffs`.
5. Publishes the two firmware binaries, build metadata, and SHA-256 checksums as assets of the GitHub Release.

The workflow does not create or move tags. A maintainer must create the version tag on the reviewed CT commit to initiate a release. Do not reuse or move a published version tag.

## Release assets

Each release publishes:

- `CT-X.Y.Z-ESP32-C3.bin`
- `CT-X.Y.Z-Classic-ESP32.bin`
- `CT-X.Y.Z-BUILD-METADATA.json`
- `CT-X.Y.Z-SHA256SUMS.txt`

Metadata records the exact source commit, toolchain, partition scheme, workflow run, firmware sizes and hashes. It explicitly distinguishes CI validation from physical hardware testing.

## Verification limits

A successful release workflow proves the native tests, standalone-boundary check, and firmware compilation for the recorded toolchain and targets. It does not prove physical operation, runtime heap/stack margins, radio behavior, OTA recovery, or peripheral compatibility. Those results must be measured and documented separately.

## APPLICATION dependency policy

APPLICATION repositories consume a published CT version or an exact CT commit. They do not publish CT releases and must not modify CT version tags. Pinning an exact stable tag is preferred for reproducible application builds; the full CT commit SHA must also be recorded in integration build metadata.
