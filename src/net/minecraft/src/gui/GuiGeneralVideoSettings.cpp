#include "net/minecraft/src/gui/UiStrings.h"
#include "GuiGeneralVideoSettings.h"

#include "enums/EnumOptions.h"
#include "core/GameSettings.h"
#include "GuiButton.h"
#include "GuiSmallButton.h"
#include "GuiSlider.h"
#include "HudSafeArea.h"
#include "core/Minecraft.h"
#include "ScaledResolution.h"
#include "StringTranslate.h"
#include "platform/PlatformConfig.h"

GuiGeneralVideoSettings::GuiGeneralVideoSettings(GuiScreen *parent, GameSettings *gameSettings)
	: parentScreen(parent)
	, settings(gameSettings)
	, screenTitle(uiText("General Video Settings"))
{
}

void GuiGeneralVideoSettings::initGui()
{
	controlList.clear();
	EnumOptions *shownOptions[] = {
		EnumOptions::GRAPHICS,
		EnumOptions::RENDER_DISTANCE_FINE,
		EnumOptions::AO_LEVEL,
		EnumOptions::FRAMERATE_LIMIT,
		EnumOptions::ANAGLYPH,
		EnumOptions::VIEW_BOBBING,
		EnumOptions::GUI_SCALE,
		EnumOptions::ADVANCED_OPENGL,
		EnumOptions::FOG_FANCY,
		EnumOptions::FOG_START,
		EnumOptions::BRIGHTNESS,
		EnumOptions::HUD_SAFE_AREA,
#if PLATFORM_PC
		EnumOptions::FOCUS_ON,
		EnumOptions::MULTI_GPU,
#endif
	};

	int_t optionIndex = 0;
	for (EnumOptions *option : shownOptions)
	{
		const int_t x = width / 2 - 155 + (optionIndex % 2) * 160;
		const int_t y = height / 6 + 21 * (optionIndex / 2) - 10;
		if (!option->getEnumFloat())
			controlList.push_back(new GuiSmallButton(option->returnEnumOrdinal(), x, y,
				option, settings->getKeyBinding(option)));
		else
			controlList.push_back(new GuiSlider(option->returnEnumOrdinal(), x, y,
				option, settings->getKeyBinding(option), settings->getOptionFloatValue(option)));
		++optionIndex;
	}

	StringTranslate *translate = StringTranslate::getInstance();
	controlList.push_back(new GuiButton(200, width / 2 - 100,
		height / 6 + 168 + 11, translate->translateKey("gui.done")));
}

void GuiGeneralVideoSettings::actionPerformed(GuiButton *button)
{
	if (button == nullptr || !button->enabled)
		return;

	if (button->id == 200)
	{
		settings->saveOptions();
		mc->displayGuiScreen(parentScreen);
		return;
	}

	if (button->id < 100)
	{
		auto *optionButton = dynamic_cast<GuiSmallButton *>(button);
		if (optionButton == nullptr)
			return;
		const int_t previousGuiScale = settings->guiScale;
		EnumOptions *option = optionButton->returnEnumOptions();
		settings->setOptionValue(option, 1);
		button->displayString = settings->getKeyBinding(option);
		if (option == EnumOptions::BRIGHTNESS || option == EnumOptions::AO_LEVEL)
			return;
		if (settings->guiScale != previousGuiScale)
		{
			ScaledResolution resolution(mc->gameSettings, mc->displayWidth, mc->displayHeight);
			setWorldAndResolution(mc, resolution.getScaledWidth(), resolution.getScaledHeight());
		}
	}
}

void GuiGeneralVideoSettings::drawScreen(int_t mouseX, int_t mouseY, float_t partialTick)
{
	drawDefaultBackground();
	drawCenteredString(fontRenderer, screenTitle, width / 2, 20, 0xFFFFFF);
	GuiScreen::drawScreen(mouseX, mouseY, partialTick);

	const int_t safeAreaId = EnumOptions::HUD_SAFE_AREA->returnEnumOrdinal();
	bool showSafePreview = false;
	for (GuiButton *btn : controlList)
	{
		if (btn == nullptr || btn->id != safeAreaId)
			continue;
		GuiSlider *slider = dynamic_cast<GuiSlider *>(btn);
		const bool hovered = mouseX >= btn->xPosition && mouseY >= btn->yPosition &&
			mouseX < btn->xPosition + btn->getButtonWidth() &&
			mouseY < btn->yPosition + btn->getButtonHeight();
		if (hovered || btn->isKeyboardSelected() || (slider != nullptr && slider->dragging))
			showSafePreview = true;
		break;
	}
	if (showSafePreview && settings != nullptr)
		drawHudSafeAreaPreview(width, height, settings->hudSafeArea);
}
