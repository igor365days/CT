# CT resource efficiency principle

## Status

Agreed project-wide design principle for CT. Applies to COMMON, APPLICATION, hardware/build profiles, diagnostics, networking, storage, OTA and all supporting code.

## Core principle

**Maniacal memory economy is a primary engineering principle of CT.**

CT is designed for resource-constrained ESP32 controllers. Every feature and implementation choice must be evaluated not only by its functionality, but also by its actual cost in:

- Flash;
- static RAM;
- runtime heap;
- task stack;
- temporary allocations and buffers;
- CPU time and background activity where these affect the controller's available resources.

## Required engineering approach

1. Add only functionality that has a concrete purpose.
2. Prefer the smallest implementation that fully meets the requirement.
3. Avoid duplicate state, duplicate buffers, unnecessary copies and temporary allocations.
4. Avoid bringing in libraries or frameworks when a smaller existing mechanism is sufficient.
5. Avoid defensive layers, abstractions, compatibility systems and checks that do not protect against a defined and credible failure.
6. Prefer bounded memory use and predictable allocation behavior.
7. Measure resource use on the actual target/build profile; do not infer runtime heap or stack from static build figures alone.
8. Compare resource impact before and after material changes where measurement is available.
9. Do not sacrifice required correctness, data integrity or recovery from realistic failures merely to reduce a few bytes.
10. Keep the implementation understandable and maintainable; code-golf that increases defect risk is not resource optimization.

## OTA application

The OTA implementation follows the same principle.

The controller should perform only the checks needed to detect failures in file transfer and the write/update procedure, such as:

- successful receipt of the complete file;
- integrity check of the received image;
- successful write to the inactive OTA application slot;
- successful completion of the platform OTA/boot-selection procedure.

Do not add redundant hardware identification, compatibility frameworks, duplicate image buffers, elaborate version-policy checks or speculative validation layers unless a concrete requirement or demonstrated failure justifies them.

The firmware package is prepared for a specific target before distribution. The user receives the specific OTA application image intended for that controller. The OTA runtime is not expected to perform unnecessary product-selection logic.

Data partitions and NVS must remain outside the application update operation according to the selected OTA partition layout. This is an architectural requirement, not a reason to add duplicate runtime checks.

## Review criterion

For every new module or significant change, ask:

- What concrete requirement does it satisfy?
- What is its Flash cost?
- What is its static RAM cost?
- What is its runtime heap/stack cost?
- Can the same result be achieved with fewer allocations, buffers, dependencies or code paths?
- Does the resource saving preserve required reliability?

A feature is not automatically justified because it is common practice in larger systems.

## Relationship to other CT decisions

This principle complements, and does not replace:

- COMMON / APPLICATION separation;
- data preservation and storage ownership;
- bounded diagnostics;
- non-blocking long-running operations;
- safe firmware update and recovery requirements.

When requirements appear to conflict, retain the required behavior and seek the lowest-resource implementation that satisfies it. Do not silently remove an established requirement.
