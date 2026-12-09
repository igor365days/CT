#pragma once

// Standalone CT composition: no concrete APPLICATION is selected.
// Keep this binding intentionally inert; COMMON owns the lifecycle worker.

inline void appLoadConfig() {}
inline void appSaveConfig() {}
inline bool appResetConfig() { return true; }
inline bool appFactoryReset() { return true; }
inline void appSetup() {}
inline void appLoop() {}
inline int appStop() { return 0; }

inline bool appHandleFileUpload(const CommonAppFileUploadRequest&) { return false; }

inline bool appHandleCatalogItem(const char*, const char*, size_t,
                               uint8_t*, size_t, size_t& outputLength,
                               uint8_t& outputType)
{
    outputLength = 0;
    outputType = 0;
    return false;
}

inline bool appHandleWebAction(const char*, const char*, size_t)
{
    return false;
}

inline void appWebPage();
inline void appCatalogPage(bool) { appWebPage(); }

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
