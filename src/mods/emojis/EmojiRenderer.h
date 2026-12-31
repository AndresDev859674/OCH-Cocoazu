#pragma once

#include <string>
#include <vector>

#include "java/Type.h"

class FontRenderer;
class RenderEngine;

// Emoji shortcodes (:joy:, :heart:, ...) rendered as small pixel-art icons.
//
// The game font is a bitmap ASCII font and there is no FreeType/SDL_ttf in the
// build, so system colour-emoji fonts cannot be used. The icons are generated
// at runtime into one 64x64 texture (8x8 cells, 8 columns) from the pixel maps
// below; no external asset is needed.
namespace EmojiRenderer
{
struct Emoji
{
	const char *code;   // shortcode without the colons, lowercase
	const char *name;   // human-readable name for the picker
	const char *const *rows; // 8 rows of 8 palette characters
};

const std::vector<Emoji> &emojis();

// Index of the shortcode, or -1.
int_t findCode(const std::string &code);

// Draws text, replacing :code: with an icon. Returns the final x.
// The text is drawn with the usual drop shadow; icons are drawn with a dark
// outline so they read on any background.
int_t drawString(RenderEngine *engine, FontRenderer *font, const std::string &text,
                 int_t x, int_t y, int_t color);

// Same substitution rules as drawString, for layout.
int_t stringWidth(FontRenderer *font, const std::string &text);

// Draws one icon at (x, y), 8x8 pixels.
void drawIcon(RenderEngine *engine, int_t index, int_t x, int_t y);

constexpr int_t ICON_SIZE = 8;
constexpr int_t ICON_ADVANCE = 9;
}
