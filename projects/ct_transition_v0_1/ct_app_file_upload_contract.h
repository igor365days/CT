#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Bounded COMMON -> APPLICATION streaming upload descriptor.
// The data pointer is borrowed from WebServer::upload() and remains valid only
// until COMMON receives the matching completion acknowledgement.
static const size_t COMMON_APP_FILE_UPLOAD_FILENAME_MAX = 63;
static const size_t COMMON_APP_FILE_UPLOAD_CHUNK_MAX = 4096;
static const size_t COMMON_APP_FILE_UPLOAD_TOTAL_MAX = 262144;

enum class CommonAppFileUploadEvent : uint8_t
{
    NONE,
    START,
    WRITE,
    FINISH,
    ABORT
};

struct CommonAppFileUploadRequest
{
    CommonAppFileUploadEvent event;
    const uint8_t* data;
    size_t length;
    size_t totalSize;
    uint8_t context; // Opaque APPLICATION-owned route context; CT never interprets it.
    char filename[COMMON_APP_FILE_UPLOAD_FILENAME_MAX + 1];
};

// A deferred abort is a two-byte, worker-consumed cleanup latch. It reuses the
// existing APPLICATION loop and mailbox consumer; it creates no task or queue.
struct CommonAppFileUploadAbortLatch
{
    uint8_t context;
    bool pending;
};

inline void commonAppFileUploadDeferAbort(CommonAppFileUploadAbortLatch& latch,
                                          uint8_t context)
{
    latch.context = context;
    latch.pending = true;
}

inline bool commonAppFileUploadTakeDeferredAbort(
    CommonAppFileUploadAbortLatch& latch,
    CommonAppFileUploadRequest& request)
{
    if (!latch.pending) return false;
    request = {};
    request.event = CommonAppFileUploadEvent::ABORT;
    request.context = latch.context;
    latch.pending = false;
    return true;
}

inline bool commonAppFileUploadFilenameValid(const char* filename)
{
    if (filename == nullptr || filename[0] == '\0') return false;
    size_t length = 0;
    for (; filename[length] != '\0'; ++length)
    {
        const unsigned char c = static_cast<unsigned char>(filename[length]);
        if (length >= COMMON_APP_FILE_UPLOAD_FILENAME_MAX) return false;
        // Accept ordinary UTF-8 filename bytes and common punctuation.
        // Reject path separators, control bytes and characters unsafe in paths.
        if (c < 0x20 || c == 0x7f || c == '/' || c == '\\')
            return false;
    }
    if (length == 0 || (length == 1 && filename[0] == '.') ||
        (length == 2 && filename[0] == '.' && filename[1] == '.'))
        return false;
    return true;
}

inline bool commonAppFileUploadRequestValid(
    const CommonAppFileUploadRequest& request)
{
    switch (request.event)
    {
        case CommonAppFileUploadEvent::START:
            return commonAppFileUploadFilenameValid(request.filename) &&
                   request.length == 0 && request.data == nullptr &&
                   request.totalSize <= COMMON_APP_FILE_UPLOAD_TOTAL_MAX;
        case CommonAppFileUploadEvent::WRITE:
            return request.data != nullptr && request.length > 0 &&
                   request.length <= COMMON_APP_FILE_UPLOAD_CHUNK_MAX &&
                   request.totalSize == 0 && request.filename[0] == '\0';
        case CommonAppFileUploadEvent::FINISH:
        case CommonAppFileUploadEvent::ABORT:
            return request.data == nullptr && request.length == 0 &&
                   request.totalSize == 0 && request.filename[0] == '\0';
        default:
            return false;
    }
}
