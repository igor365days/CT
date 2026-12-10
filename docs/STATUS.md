# CT — current status

Last verified: 2026-12-10. GitHub is the source of truth.

## Repository state

- Repository: `igor365days/CT`
- Branch: `main`
- Current main: `81b2b4f203e3b133c16e5993de40a5acee93ce38`
- PR #1 (ecosystem architecture documentation): merged.
- PR #2 (CT / APPLICATION web boundary): merged.
- Main was not rewritten.

The current main includes the standalone CT composition and the generic CT / APPLICATION boundary. The standalone composition selects no concrete APPLICATION.

## Standalone product

The primary firmware product of this repository is CT-only:

- CT system services and public APIs are compiled from `projects/ct_transition_v0_1/`.
- `ct_application_binding.h` is the generic no-APPLICATION composition binding.
- No ScalePrinter implementation is required by the standalone build.
- The build stages the CT source and creates the generated `ct_build_info.h` in the build directory; generated build metadata is not maintained as application source in the repository.

The runtime currently supports one APPLICATION worker. A multi-application dispatcher is not implemented.

## CI verification on current main

All three post-merge workflows completed successfully:

- [CT platform validation, run 48542191829](https://github.com/igor365days/CT/actions/runs/48542191829): native tests and standalone firmware compile for ESP32-C3 and Classic ESP32.
- [CT + ScalePrinter integration, run 48542191848](https://github.com/igor365days/CT/actions/runs/48542191848): integration firmware compile for both targets.
- [ScalePrinter native tests, run 48542207408](https://github.com/igor365days/ScalePrinter/actions/runs/48542207408): application native tests.

Build profile for CT firmware jobs:
- Espressif Arduino core: `3.3.12`
- Partition: `min_spiffs`
- ESP32-C3 FQBN: `esp32:esp32:esp32c3:PartitionScheme=min_spiffs`
- Classic ESP32 FQBN: `esp32:esp32:esp32:PartitionScheme=min_spiffs`

The standalone workflow uploads target-specific firmware build directories as GitHub Actions artifacts. Artifact retention is 14 days.

## Integration workflow transition

The integration workflow still exists in CT as a temporary compatibility/integration check. It checks out ScalePrinter externally, stages its application headers beside CT, and compiles the combined image. It is not part of the standalone CT firmware product.

The intended next step is to establish CT as a versioned external dependency and move the integration firmware workflow to the ScalePrinter repository. Do not remove the CT-side integration check until the replacement workflow in ScalePrinter is implemented and verified.

## Resource and verification limits

Previously recorded build-size measurements are compile-time Flash and global RAM figures only; they are not runtime heap or stack measurements. This status update does not claim new resource measurements from the post-merge runs.

Not measured by CI:
- runtime free heap, largest free block, task stack high-water marks, or CPU load;
- physical behavior on ESP32-C3 or Classic ESP32;
- Wi-Fi recovery, OTA, HTTP streaming, upload recovery, UART devices, scales, or printers on real hardware.

A successful compile is not a physical test result.

## Next steps

1. Review and merge the standalone CT baseline changes only after their CI passes.
2. Prepare and validate the first CT release/tag from a reviewed main revision.
3. Move integration firmware compilation into ScalePrinter using a pinned CT tag/SHA.
4. Remove the temporary CT-side integration workflow only after the ScalePrinter workflow passes for both targets.
5. Perform and record physical tests separately.
