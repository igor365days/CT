#pragma once

// Included after CT's WebServer, authentication and upload mailbox definitions.
// CT-owned protected HTTP registration and request/response helpers.
// APPLICATION receives callbacks and value copies only; WebServer never escapes CT.
bool commonWebRegisterRoute(const char* path, CommonWebMethod method, void (*handler)())
{
    if (path == nullptr || path[0] == '\0' || handler == nullptr ||
        commonWebRoutesRegistered) return false;
    HTTPMethod httpMethod = HTTP_ANY;
    switch (method) {
        case CommonWebMethod::GET: httpMethod = HTTP_GET; break;
        case CommonWebMethod::POST: httpMethod = HTTP_POST; break;
        case CommonWebMethod::PUT: httpMethod = HTTP_PUT; break;
        case CommonWebMethod::DELETE: httpMethod = HTTP_DELETE; break;
        case CommonWebMethod::ANY: httpMethod = HTTP_ANY; break;
        default: return false;
    }
    server.on(path, httpMethod, [handler]() {
        if (!requireWebAuth()) return;
        handler();
    });
    return true;
}

static bool submitCommonApplicationUploadEvent(CommonAppFileUploadEvent event,
                                                 uint8_t applicationContext,
                                                 const uint8_t* data = nullptr,
                                                 size_t length = 0,
                                                 size_t totalSize = 0,
                                                 const char* filename = nullptr)
{
    CommonAppFileUploadRequest request = {};
    request.event = event;
    request.context = applicationContext;
    request.data = data;
    request.length = length;
    request.totalSize = totalSize;
    if (filename != nullptr) {
        const size_t filenameLength = strlen(filename);
        if (filenameLength > COMMON_APP_FILE_UPLOAD_FILENAME_MAX) {
            applicationFileUploadHttpError = true;
            applicationFileUploadErrorStage = 2;
            return false;
        }
        memcpy(request.filename, filename, filenameLength + 1);
    }
    if (!commonSubmitApplicationFileUpload(request)) {
        if (event == CommonAppFileUploadEvent::ABORT) {
            // The worker may still be finishing a previous mailbox item. Keep
            // cleanup pending until its next normal mailbox-consumer pass.
            commonDeferApplicationFileUploadAbort(applicationContext);
        } else {
            applicationFileUploadHttpError = true;
            applicationFileUploadErrorStage =
                static_cast<uint8_t>(30 + applicationFileUploadSubmitError);
        }
        return false;
    }
    return true;
}

static void handleCommonApplicationUploadData(uint8_t applicationContext)
{
    HTTPUpload& upload = server.upload();
    if (upload.status != UPLOAD_FILE_START &&
        applicationFileUploadHttpError && applicationFileUploadErrorStage == 1)
        return;

    if (upload.status == UPLOAD_FILE_START)
    {
        applicationFileUploadHttpError = false;
        applicationFileUploadErrorStage = 0;
        applicationFileUploadSubmitError = 0;
        if (!isWebSessionAuthenticated()) {
            applicationFileUploadHttpError = true;
            applicationFileUploadErrorStage = 1;
            (void)requireWebAuth();
            return;
        }
        size_t declaredSize = 0;
        if (server.hasArg("size")) {
            const String sizeText = server.arg("size");
            if (sizeText.length() == 0 || sizeText.length() > 9) {
                applicationFileUploadHttpError = true;
                applicationFileUploadErrorStage = 2;
                return;
            }
            for (size_t i = 0; i < sizeText.length(); ++i) {
                if (sizeText[i] < '0' || sizeText[i] > '9') {
                    applicationFileUploadHttpError = true;
                    applicationFileUploadErrorStage = 2;
                    return;
                }
            }
            declaredSize = static_cast<size_t>(strtoul(sizeText.c_str(), nullptr, 10));
            if (declaredSize == 0 || declaredSize > COMMON_APP_FILE_UPLOAD_TOTAL_MAX) {
                applicationFileUploadHttpError = true;
                applicationFileUploadErrorStage = 2;
                return;
            }
        }
        if (!submitCommonApplicationUploadEvent(CommonAppFileUploadEvent::START,
                applicationContext, nullptr, 0, declaredSize, upload.filename.c_str())) {
            const uint8_t detail = applicationFileUploadSubmitError;
            (void)submitCommonApplicationUploadEvent(CommonAppFileUploadEvent::ABORT,
                applicationContext);
            applicationFileUploadSubmitError = detail;
        }
    }
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (applicationFileUploadHttpError) return;
        if (!submitCommonApplicationUploadEvent(CommonAppFileUploadEvent::WRITE,
                applicationContext, upload.buf, upload.currentSize)) {
            const uint8_t writeErrorDetail = applicationFileUploadSubmitError;
            (void)submitCommonApplicationUploadEvent(CommonAppFileUploadEvent::ABORT,
                applicationContext);
            applicationFileUploadSubmitError = writeErrorDetail;
            applicationFileUploadErrorStage = 4;
        }
    }
    else if (upload.status == UPLOAD_FILE_END)
    {
        if (!applicationFileUploadHttpError &&
            !submitCommonApplicationUploadEvent(CommonAppFileUploadEvent::FINISH,
                applicationContext)) {
            const uint8_t finishErrorDetail = applicationFileUploadSubmitError;
            (void)submitCommonApplicationUploadEvent(CommonAppFileUploadEvent::ABORT,
                applicationContext);
            applicationFileUploadSubmitError = finishErrorDetail;
            applicationFileUploadErrorStage = 5;
        }
    }
    else if (upload.status == UPLOAD_FILE_ABORTED)
    {
        applicationFileUploadHttpError = true;
        applicationFileUploadErrorStage = 6;
        (void)submitCommonApplicationUploadEvent(CommonAppFileUploadEvent::ABORT,
            applicationContext);
    }
}

static void handleCommonApplicationUploadComplete()
{
    // The upload callback already emitted the authentication response.
    if (applicationFileUploadHttpError && applicationFileUploadErrorStage == 1) {
        applicationFileUploadHttpError = false;
        applicationFileUploadErrorStage = 0;
        return;
    }
    if (!requireWebAuth()) return;
    server.sendHeader("Cache-Control", "no-store");
    char response[96];
    if (applicationFileUploadHttpError) {
        snprintf(response, sizeof(response),
                 "{\"ok\":false,\"error\":\"upload_failed\",\"stage\":%u,\"detail\":%u}",
                 static_cast<unsigned>(applicationFileUploadErrorStage),
                 static_cast<unsigned>(applicationFileUploadSubmitError));
    } else {
        strcpy(response, "{\"ok\":true}");
    }
    server.send(applicationFileUploadHttpError ? 500 : 200,
                "application/json; charset=UTF-8", response);
    applicationFileUploadHttpError = false;
    applicationFileUploadErrorStage = 0;
}

bool commonWebRegisterUploadRoute(const char* path, uint8_t applicationContext)
{
    if (path == nullptr || path[0] == '\0' || commonWebRoutesRegistered) return false;
    server.on(path, HTTP_POST, handleCommonApplicationUploadComplete,
        [applicationContext]() {
            handleCommonApplicationUploadData(applicationContext);
        });
    return true;
}

bool commonWebHasArg(const char* name)
{
    return name != nullptr && server.hasArg(name);
}

String commonWebArg(const char* name)
{
    return name == nullptr ? String() : server.arg(name);
}

void commonWebSend(int status, const char* contentType, const char* body)
{
    server.send(status, contentType == nullptr ? "text/plain" : contentType,
                body == nullptr ? "" : body);
}

void commonWebSendHeader(const char* name, const char* value)
{
    if (name != nullptr && value != nullptr) server.sendHeader(name, value);
}

void commonWebSetContentLength(size_t length)
{
    server.setContentLength(length);
}

void commonWebSendContent(const uint8_t* data, size_t length)
{
    if (data != nullptr && length > 0)
        server.sendContent(reinterpret_cast<const char*>(data), length);
    else
        server.sendContent("", 0);
}

void commonWebAbortResponse()
{
    // A fixed Content-Length response must remain incomplete on failure. Closing
    // the client socket makes the browser reject it instead of accepting a
    // truncated body as a successful HTTP response.
    server.client().stop();
}
