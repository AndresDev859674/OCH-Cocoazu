#pragma once

#include "GuiScreen.h"

class GuiButton;
class GameSettings;

// Debug options menu in the Java UI style (the non-Legacy counterpart of
// LegacyDebugOptions). Opened with Shift+F3. Same entries and world actions:
// FPS/coordinates/extended info toggles, set day, game mode, keep inventory and
// kill entities; the world-changing ones are disabled in multiplayer.
class GuiDebugOptions : public GuiScreen
{
public:
	GuiDebugOptions(GuiScreen *parent, GameSettings *settings);

	void initGui() override;
	void drawScreen(int_t mouseX, int_t mouseY, float_t partialTick) override;
	void actionPerformed(GuiButton *button) override;

protected:
	void keyTyped(char_t c, int_t key) override;

private:
	void syncControls();
	void setCreativeMode(bool creative);
	void setDay();
	void killEntities();

	GuiScreen *parentScreen;
	GameSettings *settings;
	GuiButton *showFpsButton;
	GuiButton *showCoordinatesButton;
	GuiButton *extendedInfoButton;
	GuiButton *gameModeButton;
	GuiButton *keepInventoryButton;
	bool multiplayer;
};
