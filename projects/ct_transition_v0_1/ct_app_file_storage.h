#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <LittleFS.h>
#include "ct_app_file_storage_contract.h"

// COMMON-owned APPLICATION filesystem service.
// One on-demand file slot; callers provide all transfer buffers. No worker,
// queue, temporary heap buffer, or filesystem object escapes this interface.
// APPLICATION file paths are rooted at / and must not traverse directories.

enum class CommonAppFileMode : uint8_t { CLOSED, READ, WRITE };

static File commonAppFileSlot;
static CommonAppFileMode commonAppFileMode = CommonAppFileMode::CLOSED;
static bool commonAppFileMountAttempted = false;
static bool commonAppFileMounted = false;

inline bool commonAppFileEnsureMounted()
{
    if (commonAppFileMounted) return true;
    if (commonAppFileMountAttempted) return false;
    commonAppFileMountAttempted = true;
    // Never format implicitly: a mount failure must preserve existing data.
    commonAppFileMounted = LittleFS.begin(false);
    return commonAppFileMounted;
}

// Called by COMMON during boot configuration, before Wi-Fi and web startup.
// Later file operations reuse this mounted instance without extra work.
inline bool commonAppFileInitialize()
{
    return commonAppFileEnsureMounted();
}

inline bool commonAppFileClose()
{
    if (commonAppFileMode == CommonAppFileMode::CLOSED) return true;
    commonAppFileSlot.close();
    commonAppFileMode = CommonAppFileMode::CLOSED;
    return true;
}

inline bool commonAppFileMakeDirectory(const char* path)
{
    return commonAppFilePathValid(path) && commonAppFileEnsureMounted() &&
           (LittleFS.exists(path) || LittleFS.mkdir(path));
}

inline bool commonAppFileOpenRead(const char* path, size_t& fileSize)
{
    fileSize = 0;
    if (!commonAppFilePathValid(path) || !commonAppFileEnsureMounted()) return false;
    commonAppFileClose();
    commonAppFileSlot = LittleFS.open(path, "r");
    if (!commonAppFileSlot) return false;
    commonAppFileMode = CommonAppFileMode::READ;
    fileSize = commonAppFileSlot.size();
    return true;
}

inline bool commonAppFileOpenWrite(const char* path)
{
    if (!commonAppFilePathValid(path) || !commonAppFileEnsureMounted()) return false;
    commonAppFileClose();
    commonAppFileSlot = LittleFS.open(path, "w");
    if (!commonAppFileSlot) return false;
    commonAppFileMode = CommonAppFileMode::WRITE;
    return true;
}

inline int commonAppFileRead(uint8_t* destination, size_t capacity)
{
    if (commonAppFileMode != CommonAppFileMode::READ ||
        destination == nullptr || capacity == 0) return -1;
    return static_cast<int>(commonAppFileSlot.read(destination, capacity));
}

inline size_t commonAppFileWrite(const uint8_t* source, size_t length)
{
    if (commonAppFileMode != CommonAppFileMode::WRITE ||
        source == nullptr || length == 0) return 0;
    return commonAppFileSlot.write(source, length);
}

// Bounded random-access read used by APPLICATION for HTTP preview streaming.
// Uses a local File handle so it does not disturb the shared upload/catalog slot.
inline bool commonAppFileReadAt(const char* path, size_t offset,
                                uint8_t* destination, size_t capacity,
                                size_t& fileSize, size_t& bytesRead)
{
    fileSize = 0;
    bytesRead = 0;
    if (!commonAppFilePathValid(path) || destination == nullptr ||
        capacity == 0 || !commonAppFileEnsureMounted()) return false;
    File file = LittleFS.open(path, "r");
    if (!file) return false;
    fileSize = file.size();
    if (offset > fileSize || !file.seek(static_cast<uint32_t>(offset))) {
        file.close();
        return false;
    }
    bytesRead = file.read(destination, capacity);
    file.close();
    return true;
}

inline bool commonAppFileExists(const char* path)
{
    return commonAppFilePathValid(path) && commonAppFileEnsureMounted()
        && LittleFS.exists(path);
}

inline bool commonAppFileRemove(const char* path)
{
    if (!commonAppFilePathValid(path) || !commonAppFileEnsureMounted()) return false;
    if (commonAppFileMode != CommonAppFileMode::CLOSED) commonAppFileClose();
    return !LittleFS.exists(path) || LittleFS.remove(path);
}

inline bool commonAppFileRename(const char* from, const char* to)
{
    if (!commonAppFilePathValid(from) || !commonAppFilePathValid(to) ||
        !commonAppFileEnsureMounted()) return false;
    commonAppFileClose();
    return LittleFS.rename(from, to);
}

// Report currently available LittleFS bytes without allocating a buffer.
// This is a snapshot; subsequent writes can still fail due to filesystem metadata.
struct CommonAppFileCapacity
{
    size_t totalBytes;
    size_t usedBytes;
    size_t freeBytes;
};

// Capacity values are one synchronous snapshot. Failure leaves all outputs zero.
inline bool commonAppFileCapacity(CommonAppFileCapacity& capacity)
{
    capacity.totalBytes = 0;
    capacity.usedBytes = 0;
    capacity.freeBytes = 0;
    if (!commonAppFileEnsureMounted()) return false;
    const size_t total = LittleFS.totalBytes();
    const size_t used = LittleFS.usedBytes();
    if (total == 0 || used > total) return false;
    capacity.totalBytes = total;
    capacity.usedBytes = used;
    capacity.freeBytes = total - used;
    return true;
}

// Backward-compatible free-space API, derived from the same snapshot.
inline bool commonAppFileFreeBytes(size_t& freeBytes)
{
    freeBytes = 0;
    CommonAppFileCapacity capacity = {};
    if (!commonAppFileCapacity(capacity)) return false;
    freeBytes = capacity.freeBytes;
    return true;
}

inline bool commonAppFileSize(const char* path, size_t& fileSize)
{
    fileSize = 0;
    if (!commonAppFilePathValid(path) || !commonAppFileEnsureMounted()) return false;
    File file = LittleFS.open(path, "r");
    if (!file) return false;
    fileSize = file.size();
    file.close();
    return true;
}

// APPLICATION-requested, on-demand cleanup of a flat asset directory.
// No directory handle or file list escapes COMMON; only one entry name is
// materialized at a time because the ESP32 FS API returns String from name().
inline bool commonAppFileClearDirectory(const char* path)
{
    if (!commonAppFilePathValid(path) || !commonAppFileEnsureMounted())
        return false;
    commonAppFileClose();
    if (!LittleFS.exists(path)) return true;

    // Reopen the directory after each removal so deleting an entry cannot
    // invalidate the iterator or cause the next entry to be skipped.
    while (true) {
        File directory = LittleFS.open(path, "r");
        if (!directory || !directory.isDirectory()) {
            directory.close();
            return false;
        }
        File entry = directory.openNextFile();
        if (!entry) {
            directory.close();
            return true;
        }
        String entryPath = entry.name();
        const bool isDirectory = entry.isDirectory();
        entry.close();
        directory.close();

        if (isDirectory || !commonAppFilePathValid(entryPath.c_str()) ||
            !LittleFS.remove(entryPath.c_str()))
            return false;
    }
}

typedef bool (*CommonAppFileEntryPredicate)(const char* entryPath,
                                            bool isDirectory,
                                            void* context);
typedef bool (*CommonAppFileInventoryPredicate)(const char* entryPath,
                                                bool isDirectory,
                                                size_t fileSize,
                                                void* context);

// Find one directory entry without exposing a LittleFS File/String handle to
// APPLICATION. The caller can remove the returned entry and repeat the scan;
// this avoids invalidating an active directory iterator during cleanup.
// Find one matching direct child. The iterator and every entry handle are
// closed before returning; no filesystem object crosses the API boundary.
inline bool commonAppFileFindDirectoryEntryWithMetadata(
    const char* directoryPath,
    CommonAppFileInventoryPredicate predicate,
    void* context,
    char* resultPath,
    size_t resultCapacity,
    bool& found)
{
    found = false;
    if (resultPath != nullptr && resultCapacity > 0) resultPath[0] = '\0';
    if (!commonAppFileDirectoryPathValid(directoryPath) || predicate == nullptr ||
        resultPath == nullptr || resultCapacity == 0 ||
        !commonAppFileEnsureMounted())
        return false;
    commonAppFileClose();

    if (!LittleFS.exists(directoryPath)) return true;
    File directory = LittleFS.open(directoryPath, "r");
    if (!directory || !directory.isDirectory()) {
        directory.close();
        return false;
    }

    bool ok = true;
    while (true) {
        // File::available() reports byte availability, not directory entries.
        // Clear errno so EOF can be distinguished from a readdir/open failure.
        errno = 0;
        File entry = directory.openNextFile();
        if (!entry) {
            if (errno != 0) ok = false;
            break;
        }
        String entryName = entry.name();
        const bool isDirectory = entry.isDirectory();
        const size_t fileSize = isDirectory ? 0 : entry.size();
        entry.close();

        char entryPath[64] = {};
        const char* name = entryName.c_str();
        int length = 0;
        if (name != nullptr && name[0] == '/') {
            length = snprintf(entryPath, sizeof(entryPath), "%s", name);
        } else if (strcmp(directoryPath, "/") == 0) {
            length = snprintf(entryPath, sizeof(entryPath), "/%s",
                              name == nullptr ? "" : name);
        } else {
            length = snprintf(entryPath, sizeof(entryPath), "%s/%s",
                              directoryPath, name == nullptr ? "" : name);
        }
        if (length <= 0 || static_cast<size_t>(length) >= sizeof(entryPath) ||
            !commonAppFilePathValid(entryPath)) {
            ok = false;
            break;
        }
        if (predicate(entryPath, isDirectory, fileSize, context)) {
            const size_t pathLength = strlen(entryPath);
            if (pathLength + 1 > resultCapacity) {
                ok = false;
            } else {
                memcpy(resultPath, entryPath, pathLength + 1);
                found = true;
            }
            break;
        }
    }
    directory.close();
    if (!ok) {
        resultPath[0] = '\0';
        found = false;
    }
    return ok;
}

// Backward-compatible path/type lookup. The original predicate signature is
// retained for existing APPLICATION source code.
inline bool commonAppFileFindDirectoryEntry(
    const char* directoryPath,
    CommonAppFileEntryPredicate predicate,
    void* context,
    char* resultPath,
    size_t resultCapacity,
    bool& found)
{
    if (predicate == nullptr) {
        found = false;
        if (resultPath != nullptr && resultCapacity > 0) resultPath[0] = '\0';
        return false;
    }
    struct LegacyContext {
        CommonAppFileEntryPredicate predicate;
        void* user;
    } legacy = {predicate, context};
    return commonAppFileFindDirectoryEntryWithMetadata(
        directoryPath,
        [](const char* path, bool isDirectory, size_t, void* opaque) -> bool {
            LegacyContext* state = static_cast<LegacyContext*>(opaque);
            return state->predicate(path, isDirectory, state->user);
        },
        &legacy, resultPath, resultCapacity, found);
}

// Inventory uses canonical absolute directory paths so returned child paths
// have one unambiguous representation. The root is the sole trailing-slash path.
inline bool commonAppFileInventoryDirectoryPathValid(const char* path)
{
    if (!commonAppFileDirectoryPathValid(path)) return false;
    if (strcmp(path, "/") == 0) return true;
    const size_t length = strlen(path);
    return path[length - 1] != '/' && strstr(path, "//") == nullptr;
}

// Validate a continuation cursor as one direct child of the scanned directory.
inline bool commonAppFileInventoryCursorValid(const char* directoryPath,
                                              const char* afterPath)
{
    if (afterPath == nullptr || afterPath[0] == '\0') return true;
    if (!commonAppFilePathValid(afterPath)) return false;

    const char* child = nullptr;
    if (strcmp(directoryPath, "/") == 0) {
        child = afterPath + 1;
    } else {
        const size_t directoryLength = strlen(directoryPath);
        if (strncmp(afterPath, directoryPath, directoryLength) != 0 ||
            afterPath[directoryLength] != '/') return false;
        child = afterPath + directoryLength + 1;
    }
    return child != nullptr && child[0] != '\0' && strchr(child, '/') == nullptr;
}

// Return the lexicographically next matching direct child after afterPath.
// A full scan is intentional: LittleFS directory order is not an API contract.
// One fixed candidate path is retained on the stack; no listing or heap buffer
// is created, and the directory is closed before this function returns.
inline bool commonAppFileInventoryNext(
    const char* directoryPath,
    const char* afterPath,
    CommonAppFileInventoryPredicate predicate,
    void* context,
    char* resultPath,
    size_t resultCapacity,
    bool& found,
    bool& resultIsDirectory,
    size_t& resultFileSize)
{
    found = false;
    resultIsDirectory = false;
    resultFileSize = 0;
    // Validate the cursor before clearing output: callers may reuse one buffer
    // for both afterPath and resultPath.
    if (!commonAppFileInventoryDirectoryPathValid(directoryPath) ||
        !commonAppFileInventoryCursorValid(directoryPath, afterPath) ||
        predicate == nullptr || resultPath == nullptr || resultCapacity == 0 ||
        !commonAppFileEnsureMounted()) {
        if (resultPath != nullptr && resultCapacity > 0) resultPath[0] = '\0';
        return false;
    }

    commonAppFileClose();
    // A missing path and an I/O failure may both make exists() return false.
    // Treat either as an incomplete inventory rather than an empty directory.
    if (!LittleFS.exists(directoryPath)) {
        resultPath[0] = '\0';
        return false;
    }

    File directory = LittleFS.open(directoryPath, "r");
    if (!directory || !directory.isDirectory()) {
        directory.close();
        resultPath[0] = '\0';
        return false;
    }

    char candidatePath[64] = {};
    bool candidateIsDirectory = false;
    size_t candidateFileSize = 0;
    bool candidateFound = false;
    bool ok = true;

    while (true) {
        // readdir-style APIs distinguish EOF from I/O failure through errno.
        errno = 0;
        File entry = directory.openNextFile();
        if (!entry) {
            if (errno != 0) ok = false;
            break;
        }

        String entryName = entry.name();
        const bool isDirectory = entry.isDirectory();
        const size_t fileSize = isDirectory ? 0 : entry.size();
        entry.close();

        char entryPath[64] = {};
        const char* name = entryName.c_str();
        int length = 0;
        if (name != nullptr && name[0] == '/') {
            length = snprintf(entryPath, sizeof(entryPath), "%s", name);
        } else if (strcmp(directoryPath, "/") == 0) {
            length = snprintf(entryPath, sizeof(entryPath), "/%s",
                              name == nullptr ? "" : name);
        } else {
            length = snprintf(entryPath, sizeof(entryPath), "%s/%s",
                              directoryPath, name == nullptr ? "" : name);
        }
        if (length <= 0 || static_cast<size_t>(length) >= sizeof(entryPath) ||
            !commonAppFilePathValid(entryPath)) {
            ok = false;
            break;
        }

        if (afterPath != nullptr && afterPath[0] != '\0' &&
            strcmp(entryPath, afterPath) <= 0) continue;
        if (!predicate(entryPath, isDirectory, fileSize, context)) continue;

        if (!candidateFound || strcmp(entryPath, candidatePath) < 0) {
            memcpy(candidatePath, entryPath, static_cast<size_t>(length) + 1);
            candidateIsDirectory = isDirectory;
            candidateFileSize = fileSize;
            candidateFound = true;
        }
    }

    directory.close();
    if (!ok) {
        resultPath[0] = '\0';
        return false;
    }
    if (candidateFound) {
        const size_t pathLength = strlen(candidatePath);
        if (pathLength + 1 > resultCapacity) {
            resultPath[0] = '\0';
            return false;
        }
        memcpy(resultPath, candidatePath, pathLength + 1);
        found = true;
        resultIsDirectory = candidateIsDirectory;
        resultFileSize = candidateFileSize;
    } else {
        resultPath[0] = '\0';
    }
    return true;
}

// Remove one regular file. Directory removal is deliberately not exposed.
inline bool commonAppFileRemoveFile(const char* path)
{
    if (!commonAppFilePathValid(path) || !commonAppFileEnsureMounted()) return false;
    commonAppFileClose();
    File file = LittleFS.open(path, "r");
    if (!file) return false;
    const bool isDirectory = file.isDirectory();
    file.close();
    if (isDirectory) return false;
    return LittleFS.remove(path);
}

// Replace a fully written temporary file with the target file.
// Normal-operation replacement only; power-loss recovery is intentionally out
// of scope for this project operating assumption.
inline bool commonAppFileCommitReplace(const char* temporaryPath,
                                       const char* targetPath)
{
    if (!commonAppFilePathValid(temporaryPath) ||
        !commonAppFilePathValid(targetPath) ||
        !commonAppFileEnsureMounted()) return false;
    commonAppFileClose();

    if (!LittleFS.exists(temporaryPath)) return false;
    if (LittleFS.exists(targetPath) && !LittleFS.remove(targetPath)) return false;
    return LittleFS.rename(temporaryPath, targetPath);
}
