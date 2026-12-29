#pragma once

#include <stddef.h>
#include <string.h>

// APPLICATION file paths are absolute LittleFS paths. Reject traversal and
// characters that can alter path interpretation before touching the filesystem.
inline bool commonAppFilePathValid(const char* path)
{
    if (path == nullptr || path[0] != '/' || path[1] == '\0') return false;
    size_t length = 0;
    for (; path[length] != '\0'; ++length) {
        const unsigned char c = static_cast<unsigned char>(path[length]);
        if (c < 0x20 || c == '\\' || c == ':') return false;
        if (length >= 63) return false;
    }
    return strstr(path, "..") == nullptr;
}

// Directory scans may target the filesystem root. File operations continue to
// use commonAppFilePathValid(), which deliberately rejects "/" as a file path.
inline bool commonAppFileDirectoryPathValid(const char* path)
{
    return path != nullptr && strcmp(path, "/") == 0
        ? true : commonAppFilePathValid(path);
}
