#include <assert.h>
#include <string.h>
#include "../../projects/ct_transition_v0_1/ct_app_file_upload_contract.h"

int main()
{
    CommonAppFileUploadRequest request = {};
    request.event = CommonAppFileUploadEvent::START;
    strcpy(request.filename, "products.json");
    request.totalSize = 128;
    assert(commonAppFileUploadRequestValid(request));
    request.totalSize = 0;
    assert(commonAppFileUploadRequestValid(request));
    // APPLICATION context is opaque to CT and must not constrain the transport.
    request.context = 0;
    assert(commonAppFileUploadRequestValid(request));
    request.context = 1;
    assert(commonAppFileUploadRequestValid(request));
    request.context = 2;
    assert(commonAppFileUploadRequestValid(request));
    request.context = 255;
    assert(commonAppFileUploadRequestValid(request));

    strcpy(request.filename, ".");
    assert(!commonAppFileUploadRequestValid(request));
    strcpy(request.filename, "../products.json");
    assert(!commonAppFileUploadRequestValid(request));
    strcpy(request.filename, "demo products (весы).json");
    assert(commonAppFileUploadRequestValid(request));
    strcpy(request.filename, ".products.json");
    assert(commonAppFileUploadRequestValid(request));
    strcpy(request.filename, "release..final.json");
    assert(commonAppFileUploadRequestValid(request));
    strcpy(request.filename, "bad/name.json");
    assert(!commonAppFileUploadRequestValid(request));
    strcpy(request.filename, "products.json");
    request.totalSize = COMMON_APP_FILE_UPLOAD_TOTAL_MAX + 1;
    assert(!commonAppFileUploadRequestValid(request));

    request = {};
    uint8_t bytes[COMMON_APP_FILE_UPLOAD_CHUNK_MAX] = {};
    request.event = CommonAppFileUploadEvent::WRITE;
    request.data = bytes;
    request.length = sizeof(bytes);
    request.context = 173;
    assert(commonAppFileUploadRequestValid(request));
    request.length++;
    assert(!commonAppFileUploadRequestValid(request));

    request = {};
    request.event = CommonAppFileUploadEvent::FINISH;
    assert(commonAppFileUploadRequestValid(request));
    request.event = CommonAppFileUploadEvent::ABORT;
    request.context = 173;
    assert(commonAppFileUploadRequestValid(request));

    CommonAppFileUploadAbortLatch abortLatch = {};
    assert(!commonAppFileUploadTakeDeferredAbort(abortLatch, request));
    commonAppFileUploadDeferAbort(abortLatch, 173);
    assert(commonAppFileUploadTakeDeferredAbort(abortLatch, request));
    assert(request.event == CommonAppFileUploadEvent::ABORT);
    assert(request.context == 173);
    assert(commonAppFileUploadRequestValid(request));
    assert(!commonAppFileUploadTakeDeferredAbort(abortLatch, request));

    request.event = CommonAppFileUploadEvent::NONE;
    assert(!commonAppFileUploadRequestValid(request));
    return 0;
}
