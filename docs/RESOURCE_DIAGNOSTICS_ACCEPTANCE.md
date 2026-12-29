# COMMON Resource Diagnostics Acceptance

## Baseline

- Branch: `feature/on-demand-memory-report`
- Implementation commit: `bc184875dc93a2488b3372902ec53563469d6662`
- Hardware: ESP32-D0WD-V3 and ESP32-C3
- Status: accepted as a standard COMMON feature after user review of both boards.

## Behavior

- The compact header heap indicator is sampled on page load only; no five-second polling timer remains.
- The detailed memory report is generated once when the authenticated Status page is requested.
- No diagnostic task, periodic sampler, history buffer, or new dynamic allocation subsystem is introduced.

## Reported metrics

- Total, used, current free, and minimum free Heap.
- Largest free block and free-heap/largest-block difference as an approximate fragmentation indicator.
- Free stack high-water marks for loop and APPLICATION task when present.
- APPLICATION lifecycle queue overflow counter.
- Current sketch size, free OTA space, and physical Flash capacity.

Static RAM and partition layout remain build-time/CI measurements, not runtime estimates.

## Hardware observations

| Metric | ESP32-D0WD-V3 | ESP32-C3 |
|---|---:|---:|
| Total Heap | 237 KB | 255 KB |
| Used Heap | 110 KB | 107 KB |
| Current free Heap | 127 KB | 147 KB |
| Minimum free Heap | 109 KB | 118 KB |
| Largest free block | 107 KB | 111 KB |
| Loop stack high-water | 4728 words | 4700 words |
| APPLICATION stack high-water | 3440 words | 3768 words |
| Firmware size | 1323 KB | 1382 KB |
| Free OTA space | 1920 KB | 1920 KB |
| APPLICATION queue overflows | 0 | 0 |

Values are snapshots from user-provided hardware screenshots; they are not universal thresholds.

## Conclusion

The on-demand memory report is accepted as a standard COMMON feature for both tested boards.


## LittleFS capacity in the Status page

- The authenticated `/status` request now takes one synchronous `commonAppFileCapacity()` snapshot and displays LittleFS total, used and free capacity.
- The values are shown in KiB and are independent of Heap, physical Flash capacity, firmware image size and OTA partition space.
- If the filesystem capacity API fails, the page reports that LittleFS information is unavailable; it does not substitute zero values or infer free space.
- No polling, background task, timer, history buffer or additional filesystem handle is introduced by the status display.
- UI labels are provided through the CT localization catalog in English, Ukrainian and Russian.
- Firmware compilation and catalog validation are CI checks; physical confirmation on ESP32-C3 and Classic ESP32 remains required.


## LittleFS capacity display — CI result

The authenticated CT `/status` page uses one synchronous `commonAppFileCapacity()` snapshot per request and displays total, used and free bytes in KiB. English, Ukrainian and Russian labels are localized. Failure is reported as unavailable. No periodic sampling or background work is added.

PR merge-candidate build resource profile (ESP32 Arduino core 3.3.12, `min_spiffs`, locales `en,uk,ru`), compared with PR base SHA `8460e078887e58c15e20f91b861c69ab157a16bd`:

| Target | Flash baseline | Flash candidate | Delta | Global RAM baseline | Global RAM candidate | Delta |
|---|---:|---:|---:|---:|---:|---:|
| ESP32-C3 | 1,346,501 B | 1,383,511 B | +37,010 B | 40,368 B | 40,504 B | +136 B |
| Classic ESP32 | 1,257,864 B | 1,290,564 B | +32,700 B | 49,952 B | 50,096 B | +144 B |

These are build-time measurements for the complete PR merge candidate, not runtime memory measurements or an isolated attribution to the LittleFS status block. CI passed for native tests, both standalone firmware targets, localization, baseline audit and CT + ScalePrinter integration. Physical confirmation remains pending.


## LittleFS physical hardware acceptance — 2026-12-29

The user installed the CT v1.1.0-dev PR build from CI run #345 and supplied /status screenshots from both supported targets. The LittleFS section rendered successfully on both boards with internally consistent capacity values:

| Metric | ESP32-C3 | Classic ESP32 (ESP32-D0WD-V3) |
|---|---:|---:|
| LittleFS total | 128 KB | 128 KB |
| LittleFS used | 96 KB | 116 KB |
| LittleFS free | 32 KB | 12 KB |
| Capacity check | 96 + 32 = 128 KB | 116 + 12 = 128 KB |
| Free Heap at page snapshot | 182 KB | 210 KB |
| Minimum free Heap since boot | 152 KB | 193 KB |
| Largest free Heap block | 111 KB | 107 KB |
| Loop-task free stack minimum | 4700 words | 4752 words |
| Firmware size reported by device | 1351 KB | 1260 KB |
| Free OTA space | 1920 KB | 1920 KB |

The screenshots identify the same CT source commit 32009e1edb50da7054e40022e4244a9f6872acf5, CI build #345, and show the authenticated /status page with LittleFS capacity. These are point-in-time user-provided device observations, not stress-test or long-duration measurements. They confirm the LittleFS capacity display and arithmetic on both targets; they do not independently test inventory iteration, file removal, OTA update/rollback, or filesystem behavior under failure.

The PR head documentation update at 786ac34fe718f4e94ce1c93baa089ac8b73939dc also passed the repeated platform validation, localization validation, localization baseline audit, release workflow, and CT + ScalePrinter integration workflows (runs #52535749946, #52535749952, #52535750057, #52535749941 and #52535750131 respectively). CI results remain distinct from the physical observations above.