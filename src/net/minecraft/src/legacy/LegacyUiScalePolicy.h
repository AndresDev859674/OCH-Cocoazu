#pragma once

#include "java/Type.h"

// Preferred Legacy UI GUI scale (1..3), persisted as legacyUiScale. The
// console UI used to be pinned to 2; this is the Legacy equivalent of the
// Java "GUI Scale" option.
inline int_t legacyUiPreferredScale = 2;

inline int_t legacyUiClampPreferredScale(int_t value)
{
    if (value < 1)
        return 1;
    if (value > 3)
        return 3;
    return value;
}

inline int_t legacyUiLargeGuiScale()
{
    return legacyUiClampPreferredScale(legacyUiPreferredScale);
}

inline int_t legacyUiClampGuiScale(int_t value)
{
    if (value < 0)
        return 0;
    if (value > 3)
        return 3;
    return value;
}

inline int_t legacyUiEffectiveGuiScale(bool legacyEnabled, int_t preferredScale)
{
    return legacyEnabled ? legacyUiLargeGuiScale() : legacyUiClampGuiScale(preferredScale);
}

inline int_t legacyUiRestoreScaleAfterLoad(bool legacyEnabled, int_t loadedScale,
    bool savedRestoreWasLoaded, int_t savedRestore)
{
    if (!legacyEnabled)
        return legacyUiClampGuiScale(loadedScale);
    return savedRestoreWasLoaded
        ? legacyUiClampGuiScale(savedRestore)
        : legacyUiClampGuiScale(loadedScale);
}
