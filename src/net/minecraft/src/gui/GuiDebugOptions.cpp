#include "net/minecraft/src/gui/UiStrings.h"
#include "GuiDebugOptions.h"

#include "GuiButton.h"
#include "core/GameSettings.h"
#include "core/Minecraft.h"
#include "entities/Entity.h"
#include "entities/EntityDragon.h"
#include "entities/EntityPlayerSP.h"
#include "player/PlayerController.h"
#include "player/PlayerControllerCreative.h"
#include "player/PlayerControllerSP.h"
#include "world/World.h"
#include "world/WorldInfo.h"

namespace
{
enum DebugButtonId
{
	BUTTON_SHOW_FPS = 700,
	BUTTON_SHOW_COORDINATES = 707,
	BUTTON_EXTENDED_INFO = 701,
	BUTTON_SET_DAY = 702,
	BUTTON_GAME_MODE = 703,
	BUTTON_KEEP_INVENTORY = 704,
	BUTTON_KILL_ENTITIES = 705,
	BUTTON_DONE = 799
};

constexpr long_t TICKS_PER_DAY = 24000LL;
constexpr long_t DAY_TIME = 1000LL;
}

GuiDebugOptions::GuiDebugOptions(GuiScreen *parent, GameSettings *settingsValue)
	: parentScreen(parent)
	, settings(settingsValue)
	, showFpsButton(nullptr)
	, showCoordinatesButton(nullptr)
	, extendedInfoButton(nullptr)
	, gameModeButton(nullptr)
	, keepInventoryButton(nullptr)
	, multiplayer(false)
{
}

void GuiDebugOptions::initGui()
{
	controlList.clear();

	multiplayer = mc != nullptr && mc->isMultiplayerWorld();

	const int_t x = width / 2 - 100;
	int_t y = height / 6;
	const int_t step = 24;

	showFpsButton = new GuiButton(BUTTON_SHOW_FPS, x, y, 200, 20, "");
	controlList.push_back(showFpsButton);
	y += step;
	showCoordinatesButton = new GuiButton(BUTTON_SHOW_COORDINATES, x, y, 200, 20, "");
	controlList.push_back(showCoordinatesButton);
	y += step;
	extendedInfoButton = new GuiButton(BUTTON_EXTENDED_INFO, x, y, 200, 20, "");
	controlList.push_back(extendedInfoButton);
	y += step;
	controlList.push_back(new GuiButton(BUTTON_SET_DAY, x, y, 200, 20, uiText("Set Day")));
	y += step;
	gameModeButton = new GuiButton(BUTTON_GAME_MODE, x, y, 200, 20, "");
	controlList.push_back(gameModeButton);
	y += step;
	keepInventoryButton = new GuiButton(BUTTON_KEEP_INVENTORY, x, y, 200, 20, "");
	controlList.push_back(keepInventoryButton);
	y += step;
	controlList.push_back(new GuiButton(BUTTON_KILL_ENTITIES, x, y, 200, 20, uiText("Kill Entities")));
	y += step;
	controlList.push_back(new GuiButton(BUTTON_DONE, x, y, 200, 20, uiText("Done")));

	// World-changing actions only make sense on a local world.
	for (GuiButton *button : controlList)
	{
		if (button == nullptr)
			continue;
		if (button->id == BUTTON_SET_DAY || button->id == BUTTON_GAME_MODE ||
			button->id == BUTTON_KEEP_INVENTORY || button->id == BUTTON_KILL_ENTITIES)
			button->enabled = !multiplayer;
	}
	if (showCoordinatesButton != nullptr)
		showCoordinatesButton->enabled = !multiplayer;

	syncControls();
}

void GuiDebugOptions::syncControls()
{
	if (showFpsButton != nullptr)
		showFpsButton->displayString = std::string(uiText("Show FPS: ")) +
			(settings->showFps ? uiText("ON") : uiText("OFF"));
	if (showCoordinatesButton != nullptr)
		showCoordinatesButton->displayString = std::string(uiText("Show Coordinates: ")) +
			(settings->showCoordinates ? uiText("ON") : uiText("OFF"));
	if (extendedInfoButton != nullptr)
		extendedInfoButton->displayString = std::string(uiText("F3 Extended Info: ")) +
			(settings->showDebugInfo ? uiText("ON") : uiText("OFF"));
	if (keepInventoryButton != nullptr)
		keepInventoryButton->displayString = std::string(uiText("Keep Inventory: ")) +
			(settings->debugKeepInventory ? uiText("ON") : uiText("OFF"));
	if (gameModeButton != nullptr)
	{
		const bool creative = mc != nullptr && mc->playerController != nullptr &&
			mc->playerController->isInCreativeMode();
		gameModeButton->displayString = std::string(uiText("Game Mode: ")) +
			(creative ? uiText("Creative") : uiText("Survival"));
	}
}

void GuiDebugOptions::setDay()
{
	if (multiplayer || mc == nullptr || mc->theWorld == nullptr)
		return;

	const long_t time = mc->theWorld->getWorldTime();
	const long_t dayStart = time - time % TICKS_PER_DAY;
	mc->theWorld->setWorldTime(dayStart + DAY_TIME);
}

void GuiDebugOptions::killEntities()
{
	if (multiplayer || mc == nullptr || mc->theWorld == nullptr)
		return;

	std::vector<Entity *> entities = mc->theWorld->getLoadedEntityList();
	for (Entity *entity : entities)
	{
		if (entity == nullptr || entity->isPlayer() || entity->isDead)
			continue;

		EntityDragon *dragon = dynamic_cast<EntityDragon *>(entity);
		if (dragon != nullptr)
		{
			dragon->setHealth(0);
			continue;
		}

		mc->theWorld->setEntityDead(entity);
	}
}

void GuiDebugOptions::setCreativeMode(bool creative)
{
	if (multiplayer || mc == nullptr || mc->theWorld == nullptr || mc->thePlayer == nullptr)
		return;

	const bool alreadyCreative = mc->playerController != nullptr && mc->playerController->isInCreativeMode();
	if (alreadyCreative == creative)
		return;

	PlayerController *oldController = mc->playerController;
	mc->playerController = creative
		? static_cast<PlayerController *>(new PlayerControllerCreative(mc))
		: static_cast<PlayerController *>(new PlayerControllerSP(mc));
	delete oldController;

	mc->playerController->onWorldChanged(mc->theWorld);
	mc->playerController->initializePlayer(mc->thePlayer);

	WorldInfo *worldInfo = mc->theWorld->getWorldInfo();
	if (worldInfo != nullptr)
		worldInfo->setGameType(creative ? 1 : 0);
}

void GuiDebugOptions::actionPerformed(GuiButton *button)
{
	if (button == nullptr || !button->enabled)
		return;

	switch (button->id)
	{
	case BUTTON_SHOW_FPS:
		settings->showFps = !settings->showFps;
		syncControls();
		return;
	case BUTTON_SHOW_COORDINATES:
		settings->showCoordinates = !settings->showCoordinates;
		settings->saveOptions();
		syncControls();
		return;
	case BUTTON_EXTENDED_INFO:
		settings->showDebugInfo = !settings->showDebugInfo;
		syncControls();
		return;
	case BUTTON_SET_DAY:
		setDay();
		return;
	case BUTTON_GAME_MODE:
		setCreativeMode(mc != nullptr && mc->playerController != nullptr &&
			!mc->playerController->isInCreativeMode());
		syncControls();
		return;
	case BUTTON_KEEP_INVENTORY:
		settings->debugKeepInventory = !settings->debugKeepInventory;
		syncControls();
		return;
	case BUTTON_KILL_ENTITIES:
		killEntities();
		return;
	case BUTTON_DONE:
		mc->displayGuiScreen(parentScreen);
		return;
	default:
		return;
	}
}

void GuiDebugOptions::drawScreen(int_t mouseX, int_t mouseY, float_t partialTick)
{
	drawDefaultBackground();
	drawCenteredString(fontRenderer, uiText("Debug Options"), width / 2, 20, 0xffffff);
	GuiScreen::drawScreen(mouseX, mouseY, partialTick);
}

void GuiDebugOptions::keyTyped(char_t c, int_t key)
{
	if (key == 1)
	{
		mc->displayGuiScreen(parentScreen);
		return;
	}
	GuiScreen::keyTyped(c, key);
}
