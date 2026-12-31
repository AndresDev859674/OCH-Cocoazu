#include "net/minecraft/src/gui/UiStrings.h"
#include "GuiEmojiTable.h"

#include "GuiButton.h"
#include "GuiChat.h"
#include "core/Minecraft.h"
#include "mods/emojis/EmojiRenderer.h"

namespace
{
constexpr int_t GRID_COLUMNS = 8;
constexpr int_t CELL = 24;
constexpr int_t GRID_TOP = 44;

int_t gridLeft(int_t width)
{
	return (width - GRID_COLUMNS * CELL) / 2;
}
}

GuiEmojiTable::GuiEmojiTable(GuiChat *parent)
	: parentChat(parent)
{
}

void GuiEmojiTable::initGui()
{
	controlList.clear();
	controlList.push_back(new GuiButton(0, width / 2 - 50, height - 32, 100, 20, uiText("Done")));
}

int_t GuiEmojiTable::cellAt(int_t mouseX, int_t mouseY) const
{
	const int_t left = gridLeft(width);
	if (mouseX < left || mouseY < GRID_TOP)
		return -1;
	const int_t column = (mouseX - left) / CELL;
	const int_t row = (mouseY - GRID_TOP) / CELL;
	if (column < 0 || column >= GRID_COLUMNS || row < 0)
		return -1;
	const int_t index = row * GRID_COLUMNS + column;
	return index < static_cast<int_t>(EmojiRenderer::emojis().size()) ? index : -1;
}

void GuiEmojiTable::mouseClicked(int_t x, int_t y, int_t button)
{
	if (button == 0)
	{
		const int_t index = cellAt(x, y);
		if (index >= 0 && parentChat != nullptr)
		{
			parentChat->insertEmoji(EmojiRenderer::emojis()[static_cast<std::size_t>(index)].code);
			mc->displayGuiScreen(parentChat);
			return;
		}
	}
	GuiScreen::mouseClicked(x, y, button);
}

void GuiEmojiTable::actionPerformed(GuiButton *button)
{
	if (button != nullptr && button->id == 0 && mc != nullptr)
	{
		mc->displayGuiScreen(parentChat);
		return;
	}
	GuiScreen::actionPerformed(button);
}

void GuiEmojiTable::drawScreen(int_t mouseX, int_t mouseY, float_t partialTick)
{
	drawDefaultBackground();
	drawCenteredString(fontRenderer, uiText("Emojis"), width / 2, 16, 0xffffff);

	const int_t hovered = cellAt(mouseX, mouseY);
	const auto &entries = EmojiRenderer::emojis();
	const int_t left = gridLeft(width);
	for (int_t i = 0; i < static_cast<int_t>(entries.size()); ++i)
	{
		const int_t cellX = left + (i % GRID_COLUMNS) * CELL;
		const int_t cellY = GRID_TOP + (i / GRID_COLUMNS) * CELL;
		if (i == hovered)
			drawRect(cellX + 1, cellY + 1, cellX + CELL - 1, cellY + CELL - 1,
				static_cast<int_t>(0x60FFFFFFu));
		EmojiRenderer::drawIcon(mc->renderEngine, i, cellX + (CELL - EmojiRenderer::ICON_SIZE) / 2,
			cellY + (CELL - EmojiRenderer::ICON_SIZE) / 2);
	}

	if (hovered >= 0)
	{
		const EmojiRenderer::Emoji &emoji = entries[static_cast<std::size_t>(hovered)];
		drawCenteredString(fontRenderer, ":" + std::string(emoji.code) + ":  " + emoji.name,
			width / 2, height - 52, 0xffff88);
	}

	GuiScreen::drawScreen(mouseX, mouseY, partialTick);
}

void GuiEmojiTable::keyTyped(char_t c, int_t key)
{
	if (key == 1)
	{
		mc->displayGuiScreen(parentChat);
		return;
	}
	GuiScreen::keyTyped(c, key);
}
