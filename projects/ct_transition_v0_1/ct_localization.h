#pragma once

#include <stddef.h>
#include <string.h>
#include "ct_localization_generated.h"

// Public CT localization API. Catalog data is immutable and stored in flash.
const char* commonLocalizationCurrentLocale();
inline bool commonLocalizationHasLocale(const char* locale)
{
    if (locale == nullptr) return false;
    for (size_t i = 0; i < CT_LOCALIZATION_LANGUAGE_COUNT; ++i)
    {
        const char* candidate = reinterpret_cast<const char*>(
            pgm_read_ptr(&CT_LOCALIZATION_LANGUAGES[i]));
        if (candidate != nullptr && strcmp(locale, candidate) == 0) return true;
    }
    return false;
}

inline size_t commonLocalizationLocaleIndex(const char* locale)
{
    if (locale == nullptr) return 0;
    for (size_t i = 0; i < CT_LOCALIZATION_LANGUAGE_COUNT; ++i)
    {
        const char* candidate = reinterpret_cast<const char*>(
            pgm_read_ptr(&CT_LOCALIZATION_LANGUAGES[i]));
        if (candidate != nullptr && strcmp(locale, candidate) == 0) return i;
    }
    return 0;
}

// Returns immutable flash-resident UTF-8 text; English is the fallback.
inline const char* commonLocalizationTranslate(const char* key, const char* locale)
{
    if (key == nullptr) return "";
    size_t first = 0;
    size_t last = CT_LOCALIZATION_COUNT;
    while (first < last)
    {
        const size_t middle = first + (last - first) / 2;
        const CtLocalizationRecord* record = &CT_LOCALIZATION_RECORDS[middle];
        const char* storedKey = reinterpret_cast<const char*>(pgm_read_ptr(&record->key));
        const int comparison = strcmp(key, storedKey);
        if (comparison == 0)
        {
            const size_t language = commonLocalizationLocaleIndex(locale);
            return reinterpret_cast<const char*>(pgm_read_ptr(&record->values[language]));
        }
        if (comparison < 0) last = middle;
        else first = middle + 1;
    }
    return key;
}

inline const char* commonLocalizationTranslateSource(const char* source, const char* locale)
{
    if (source == nullptr) return "";
    for (size_t i = 0; i < CT_LOCALIZATION_COUNT; ++i)
    {
        const CtLocalizationRecord* record = &CT_LOCALIZATION_RECORDS[i];
        const char* storedSource = reinterpret_cast<const char*>(pgm_read_ptr(&record->source));
        if (storedSource != nullptr && strcmp(source, storedSource) == 0)
        {
            const size_t language = commonLocalizationLocaleIndex(locale);
            return reinterpret_cast<const char*>(pgm_read_ptr(&record->values[language]));
        }
    }
    return source;
}

inline const char* commonLocalizationLanguageAt(size_t index)
{
    if (index >= CT_LOCALIZATION_LANGUAGE_COUNT) return nullptr;
    return reinterpret_cast<const char*>(pgm_read_ptr(&CT_LOCALIZATION_LANGUAGES[index]));
}

inline const char* commonLocalizationTranslate(const char* key)
{
    return commonLocalizationTranslate(key, commonLocalizationCurrentLocale());
}

inline const char* commonLocalizationTranslateSource(const char* source)
{
    return commonLocalizationTranslateSource(source, commonLocalizationCurrentLocale());
}
