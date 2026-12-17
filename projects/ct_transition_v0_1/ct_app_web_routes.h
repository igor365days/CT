#pragma once

#include <stddef.h>
#include <stdint.h>

// Public APPLICATION web boundary. The WebServer type and session internals
// remain private to CT; only callbacks and bounded value helpers are exposed.
enum class CommonWebMethod : uint8_t { GET, POST, PUT, DELETE, ANY };

bool commonWebRegisterRoute(const char* path, CommonWebMethod method, void (*handler)());
bool commonWebRegisterUploadRoute(const char* path, uint8_t applicationContext);
bool commonWebHasArg(const char* name);
String commonWebArg(const char* name);
void commonWebSend(int status, const char* contentType, const char* body);
void commonWebSendHeader(const char* name, const char* value);
void commonWebSetContentLength(size_t length);
void commonWebSendContent(const uint8_t* data, size_t length);
// Close the active client socket without completing a fixed-length response.
void commonWebAbortResponse();
bool commonCopyApplicationWebActionResponse(uint32_t sequence, uint8_t* output,
                                            size_t capacity, size_t& length,
                                            uint8_t& responseType);
