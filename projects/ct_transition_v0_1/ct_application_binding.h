#pragma once

// Standalone CT composition: no concrete APPLICATION is selected.
// Keep this binding intentionally inert. No APPLICATION runtime is present.
#define CT_HAS_APPLICATION 0

inline void appLoadConfig() {}
inline void appSaveConfig() {}
inline bool appResetConfig() { return true; }
inline bool appFactoryReset() { return true; }
inline void appSetup() {}
inline void appLoop() {}
inline int appStop() { return 0; }

inline bool appHandleFileUpload(const CommonAppFileUploadRequest&, uint8_t& errorCode)
{
    errorCode = 0;
    return false;
}

inline bool appHandleWebAction(const char*, const char*, size_t,
                               uint8_t*, size_t, size_t& responseLength,
                               uint8_t& responseType)
{
    responseLength = 0;
    responseType = 0;
    return false;
}

inline void appRegisterWebRoutes() {}

inline void appWebPage();

inline void appWebPage()
{
    beginHtmlStreamResponse();
    HtmlStreamWriter html;
    htmlHeaderStream(html, "Application");
    html += "<h1>No application selected</h1>";
    html += "<p>CT is running without a concrete APPLICATION.</p>";
    htmlFooterStream(html);
    html.finish();
}
