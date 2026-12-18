#pragma once

#include <stddef.h>

// Public CT localization API. The catalog is defined once by the CT runtime
// translation unit; APPLICATION translation units link to these functions.
// Locale and translation results point to immutable catalog storage. For an
// unknown key, Translate returns the caller-provided key pointer unchanged.
bool commonLocalizationHasLocale(const char* locale);
size_t commonLocalizationLocaleIndex(const char* locale);
const char* commonLocalizationCurrentLocale();
const char* commonLocalizationLanguageAt(size_t index);

const char* commonLocalizationTranslate(const char* key, const char* locale);
const char* commonLocalizationTranslate(const char* key);

