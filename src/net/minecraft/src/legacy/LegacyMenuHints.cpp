#include "LegacyMenuHints.h"
#include "net/minecraft/src/gui/ControlIcon.h"
#include "net/minecraft/src/gui/HudSafeArea.h"
#include "net/minecraft/src/gui/UiStrings.h"
#include "platform/PlatformConfig.h"
#include "LegacyHudLayout.h"

int_t legacyHintRowY(int_t screenHeight, bool splitScreen)
{
    const HudSafeInsets safe = computeHudSafeInsets(Minecraft::getMinecraft(), 0, screenHeight, splitScreen);
    // Keep the original console-reference row (997/1080 of the height) ...
    int_t row = splitScreen ? (screenHeight - 12) : (screenHeight * 997 / 1080 - 4);
    // ... but never let it ride up into the HUD. The hotbar/status cluster has
    // a fixed bottom inset, so on taller canvases the proportional row would
    // overlap it. Only when that happens is the row pushed below the hotbar.
    const int_t hudBottom = screenHeight - legacyHudBottomInset(splitScreen);
    const int_t belowHud = hudBottom + 4;
    if (row < belowHud)
        row = belowHud;
    if (row > screenHeight - 10)
        row = screenHeight - 10;
    return row - safe.bottom;
}

void drawLegacyMenuHints(Minecraft *mc, int_t screenWidth, int_t screenHeight, bool showBack)
{
#if PLATFORM_PS2
    const std::string buttons[] = {"D-Pad", "Cross", "Circle"};
#elif PLATFORM_WII || PLATFORM_XBOX
    const std::string buttons[] = {"D-Pad", "A", "B"};
#else
    const std::string buttons[] = {"Up/Down", "Enter", "Esc"};
#endif
    const std::string actions[] = {uiText("Navigate"), uiText("Select"), uiText("Back")};
    drawControlHintRow(mc, screenWidth, legacyHintRowY(screenHeight), buttons, actions, showBack ? 3 : 2);
}
