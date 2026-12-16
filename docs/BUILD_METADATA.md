# APPLICATION build metadata contract

## Purpose

CT's system-owned /status page reports the identity of the firmware composition that was compiled. APPLICATION identity is supplied by the integration build as compile-time metadata. CT does not inspect an APPLICATION, include its headers for identification, or query it at runtime.

The metadata is independent of the APPLICATION lifecycle and public API. It adds no task, timer, polling, network request, persistent state, or runtime registry. In GitHub Actions pull-request builds, the source branch is taken from `GITHUB_HEAD_REF` (falling back to `GITHUB_REF_NAME` for non-PR events); `GITHUB_SHA` continues to identify the exact checked-out build tree, which may be the PR merge commit.

For CT identity, an empty `CT_BUILD_BRANCH` is valid when a build is pinned to an immutable commit SHA and no trustworthy branch name is available. The `/status` page must display `не указана (сборка по SHA)` for that empty value. A non-empty branch is displayed unchanged. CT does not infer a branch from the SHA or substitute an APPLICATION branch.

## Contract

The integration build generates ct_build_info.h in the staged CT sketch. It retains the CT macros and may define these optional APPLICATION macros:

| Macro | Meaning | Empty/default behavior |
|---|---|---|
| CT_APP_BUILD_NAME | APPLICATION display name | Empty means no APPLICATION selected |
| CT_APP_BUILD_VERSION | APPLICATION version | Row omitted |
| CT_APP_BUILD_COMMIT | Full 40-character Git commit SHA supplied by the integration build | Row omitted |
| CT_APP_BUILD_BRANCH | Git branch | Row omitted |
| CT_APP_BUILD_PR | APPLICATION Pull Request number | Row omitted when not applicable |
| CT_APP_BUILD_RUN | CI build/run number | Row omitted |
| CT_APP_BUILD_TYPE | Build type: standalone, integration, pull_request, release, or another documented pipeline value | Defaults to standalone |

All values are C string literals. CT enforces compile-time maximums: name 64 characters, version 32, commit 40, branch 96, PR number 12, CI run 16, and build type 24. Values exceeding these limits fail compilation rather than being silently truncated. The integration build must escape backslashes, quotes, and control characters when generating the header. Do not place untrusted raw input directly into a C preprocessor string literal.

The macros are optional. projects/ct_transition_v0_1/ct_build_info.h supplies safe defaults, so standalone CT builds compile without APPLICATION metadata. An empty name renders “APPLICATION not selected”; other empty fields are omitted. A non-empty name enables the APPLICATION metadata block.

## Ownership and separation

- CT owns /status, its HTML, and all rendering.
- CT build identity remains in CT_BUILD_* macros and is displayed separately.
- APPLICATION identity uses only CT_APP_BUILD_* macros.
- CT does not include an APPLICATION header, source file, library, or name-specific condition.
- The integration pipeline stages the selected APPLICATION binding and writes the metadata header before compilation. The current CT-side compatibility workflow still builds the ScalePrinter composition; this does not limit the metadata contract, which is application-agnostic.
- APPLICATION repositories should publish their name and version as build inputs to their integration pipeline. The pipeline supplies the exact checked-out commit, the source branch when known, PR number when applicable, CI run number, and build type.
- A field that cannot be established must remain empty; do not substitute the CT commit or branch for APPLICATION values.

## HTML and resource constraints

Every metadata value is emitted through HtmlStreamWriter::writeEscaped(). Empty optional values are not rendered, except the CT source-branch row, which remains visible with the explicit SHA-build explanation when `CT_BUILD_BRANCH` is empty. The page uses its existing streaming writer and a bounded initial buffer; metadata is static flash-resident string data. No persistent RAM state is added.

## Validation

Run:

```sh
sh tests/native/run_ct_application_build_info_tests.sh
```

The test compiles the defaults (standalone) and a fully populated integration metadata set. It also covers CT source-branch display with both a non-empty branch and an empty branch. The CT platform workflow runs this test. The tag-triggered release workflow runs its existing native contract tests but does not currently invoke this metadata-specific script. The integration workflow compiles the combined firmware for ESP32-C3 and Classic ESP32.

The metadata header is generated from the exact refs checked out by the integration job; the generated values are build inputs, not a runtime handshake.

## Reusable APPLICATION integration procedure

For the complete reusable procedure—including source pinning, safe header generation, local builds, CI for both targets, provenance manifest contents, and acceptance criteria—see [APPLICATION_BUILD_INTEGRATION.md](APPLICATION_BUILD_INTEGRATION.md).