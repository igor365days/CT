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
