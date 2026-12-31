#pragma once

#include "GuiScreen.h"

class GuiButton;
class GuiChat;

// Emoji picker opened from the chat input. Shows the shortcode icons in a
// grid; clicking one inserts :code: into the chat field and returns to it.
class GuiEmojiTable : public GuiScreen
{
public:
	explicit GuiEmojiTable(GuiChat *parent);

	void initGui() override;
	void drawScreen(int_t mouseX, int_t mouseY, float_t partialTick) override;
	void mouseClicked(int_t x, int_t y, int_t button) override;
	void actionPerformed(GuiButton *button) override;

protected:
	void keyTyped(char_t c, int_t key) override;

private:
	int_t cellAt(int_t mouseX, int_t mouseY) const;

	GuiChat *parentChat;
};
