# Firmware delivery and update package policy

This document records the agreed delivery format for CT firmware builds.

## 1. Standard delivery decision

For each firmware build, determine whether the exact target firmware can be installed through the OTA mechanism supported by the controller's currently installed firmware.

### OTA is supported and verified

Provide one archive containing the complete source project required to reproduce the build, and additionally provide the compiled application `.bin` suitable for the controller's OTA updater.

The build/release process must establish that the file is an application image produced for the selected target and accepted by the project's OTA writer/partition arrangement. Do not add runtime hardware-identification or elaborate compatibility checks merely to repeat information already fixed when preparing the release.

### OTA is not supported, unavailable or not verified

Provide only the source archive, complete and ready to open/build in Arduino IDE. State the target board and required board/build settings.

Do not include an OTA `.bin` unless its compatibility has been established.

## 2. Merged images

Do not include `merged.bin` in routine delivery packages.

A merged image combines bootloader, partition table and application (and may include other address-mapped image regions depending on how it was generated). It is intended for a suitable USB/serial flashing procedure, not the standard application OTA upload path.

Provide a merged image only when a specific initial-flashing or recovery task requires it, together with the exact flashing tool, offsets/command and a verified explanation of its effect on NVS and other data partitions.

## 3. Required build information

Every delivery must identify:

- exact target board / MCU;
- source revision (commit SHA);
- build environment and relevant board settings;
- whether the binary is an application-only OTA image or another image type;
- build/CI result;
- confirmation that the artifact is an application-only OTA image for the stated build target.

Do not describe a binary as OTA-ready merely because it has a `.bin` extension.

## 4. Preservation and safety

Before recommending an update, verify that the selected update path preserves NVS, filesystem and other user-data partitions according to the active partition layout and updater implementation.

If this cannot be verified, do not instruct the user to flash the image. Prefer the source archive for Arduino IDE compilation/upload when that is the available verified path.

## 5. User's preferred workflow

The user's preferred order is:

1. Open the source archive in Arduino IDE, compile and upload over USB when convenient.
2. When the installed firmware supports a verified OTA application update, use the supplied application `.bin` through OTA instead.

The source archive remains the reproducible source of truth. The compiled binary is a convenience artifact, not a replacement for the source.
