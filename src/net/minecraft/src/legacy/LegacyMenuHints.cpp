#include "LegacyMenuHints.h"
#include "net/minecraft/src/gui/ControlIcon.h"
#include "net/minecraft/src/gui/HudSafeArea.h"
#include "net/minecraft/src/gui/UiStrings.h"
#include "platform/PlatformConfig.h"

int_t legacyHintRowY(int_t screenHeight, bool splitScreen)
{
    const HudSafeInsets safe = computeHudSafeInsets(Minecraft::getMinecraft(), 0, screenHeight, splitScreen);
    // One height for every hint row in the game: the skin menu's footer line
    // (997/1080 of the screen, minus 4), so menus, inventory, crafting, the
    // title and the in-game HUD prompts all sit exactly level.
    const int_t row = splitScreen ? (screenHeight - 12) : (screenHeight * 997 / 1080 - 4);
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
