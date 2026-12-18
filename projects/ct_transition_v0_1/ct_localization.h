#pragma once

#include <stddef.h>

// Public CT localization API. The catalog is defined once by the CT runtime
// translation unit; APPLICATION translation units link to these functions.
// Returned locale and translation pointers refer to immutable catalog storage.
// A pointer returned for an unknown key is the caller-provided key pointer.
//
// HasLocale: false for nullptr or an unsupported locale.
// LocaleIndex: catalog index; nullptr and unsupported locales resolve to 0 (en).
// CurrentLocale: active canonical locale code; stable for the firmware lifetime.
// LanguageAt: locale code at index, or nullptr when index is out of range.
// Translate(key, locale): translated value; unknown locales use English,
// nullptr keys return an empty string, and unknown keys return key unchanged.
// Translate(key): same lookup using the active CT locale.
bool commonLocalizationHasLocale(const char* locale);
size_t commonLocalizationLocaleIndex(const char* locale);
const char* commonLocalizationCurrentLocale();
const char* commonLocalizationLanguageAt(size_t index);

const char* commonLocalizationTranslate(const char* key, const char* locale);
const char* commonLocalizationTranslate(const char* key);

