# Ecosystem Operating Model

## 1. Purpose

This document defines how the CT controller ecosystem is organized and how independent APPLICATION projects are developed, integrated, tested, and released.

The ecosystem is intended to support an expanding range of controller applications without duplicating common platform services or coupling applications to one another.

## 2. Architecture

The ecosystem has three levels:

1. **Hardware platform** — the selected ESP32 controller, peripherals, and physical resource limits.
2. **CT (COMMON)** — the shared controller software platform. CT and COMMON refer to the same entity. CT owns common lifecycle, hardware-resource ownership, networking, HTTP infrastructure, storage services, OTA, authorization, and system diagnostics through public APIs.
3. **APPLICATION** — an independent application that implements product-specific behavior and uses CT through its public interfaces. Examples include ScalePrinter, ScaleServer, TesterRS, and future applications.

CT must not contain product-specific business logic. An APPLICATION must not duplicate CT services or bypass CT ownership of shared hardware and system resources.

## 3. Application model

The current firmware composition selects **one primary APPLICATION**:

`CT + selected APPLICATION + HARDWARE PROFILE + BUILD PROFILE`

This is the current implementation model. The ecosystem may contain any number of independent APPLICATION projects. Each application is built and deployed as its own firmware composition with CT.

The number of available APPLICATION projects must not be confused with the number of applications running simultaneously on one controller. Simultaneous multi-application runtime is not a current requirement and must not be introduced pre-emptively.

Adding a new APPLICATION should normally require no changes to existing applications and no product-specific changes to CT. If a genuinely missing common capability is identified, extend CT through a documented public API and validate existing applications against that change.

## 4. Responsibility boundaries

### CT owns

- controller lifecycle and the selected APPLICATION worker;
- controller identity and hardware/build profiles;
- common Wi-Fi, network, HTTP, and generic transport services;
- ownership and arbitration of shared hardware resources;
- common storage interfaces and namespaces;
- authorization, OTA, reset, maintenance, and system diagnostics;
- public contracts used by APPLICATION projects.

### Each APPLICATION owns

- its product-specific business logic and user interface;
- application-specific protocols, parsers, profiles, and workflows;
- application configuration within the CT storage contracts;
- application tests and documentation;
- its compatibility declaration and resource profile.

Applications must not depend directly on other APPLICATION projects. Shared functionality belongs in CT only when it is genuinely common and has a justified resource cost.

## 5. Adding an APPLICATION

For each new application:

1. Create or designate its own repository and record its purpose and responsibility boundary.
2. Identify the required public CT APIs before implementing parallel mechanisms.
3. Declare supported CT API/platform version, hardware targets, and build profile.
4. Implement application-specific functionality without copying CT internals or another application's code.
5. Add native tests for application logic.
6. Add or extend CT integration builds for the supported hardware targets.
7. Record exact CT and APPLICATION commit SHAs for reproducible integration builds.
8. Measure build Flash and static RAM. On hardware, measure runtime heap, minimum free heap, largest free block, stack high-water marks, and relevant CPU/background activity.
9. Record physical tests separately from automated tests and firmware compilation.
10. Update the application's STATUS and compatibility information.

## 6. Versioning and integration

- CT and each APPLICATION are developed in their own repositories.
- An application integration must use exact source revisions for reproducibility; mutable branch names alone are insufficient for release evidence.
- A CT public API change must identify affected applications and trigger their relevant native and integration checks.
- An application-only change must not require unrelated application changes.
- Breaking public API changes require an explicit migration plan and coordinated compatibility update.
- A release record must identify CT SHA, APPLICATION SHA, hardware target/profile, build result, and known limitations.

## 7. Resource discipline

Resource efficiency is a system-wide requirement, not an optimization performed only after functionality is complete.

Each component must justify its Flash, static RAM, heap, stack, CPU, background activity, network buffers, and storage-write cost. Avoid unnecessary tasks, polling, timers, dynamic allocation, duplicated state, and additional libraries.

Build metrics and runtime measurements must not be conflated. Maintain separate resource baselines for each relevant hardware target and build profile. When multiple APPLICATION products are supported by the ecosystem, assess the resource cost of each firmware composition independently.

Reliability, data integrity, and recovery must not be sacrificed to reduce resource use.

## 8. Validation levels

Report these separately:

- native tests;
- firmware compilation for a specific board and partition/build profile;
- Flash and static RAM usage from the build;
- runtime heap, fragmentation, stack, and CPU measurements on hardware;
- physical tests of peripherals and end-to-end workflows.

A passing native test or firmware build does not prove physical hardware behavior.

## 9. Source of truth

GitHub repositories are the source of truth for implementation, API contracts, compatibility, test evidence, resource baselines, known defects, and current status.

CT owns this ecosystem-level operating model. Each APPLICATION repository should link to this document and maintain only its application-specific rules and status; it should not maintain a conflicting duplicate of the ecosystem model.
