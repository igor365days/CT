#pragma once

// Display-only fallback for CT build provenance. An empty branch is valid
// when the build is pinned to an immutable commit SHA.
static inline const char* ctBuildBranchDisplayValue(const char* branch)
{
    return (branch != nullptr && branch[0] != '\\0')
        ? branch
        : "не указана (сборка по SHA)";
}
