#include "EmojiRenderer.h"

#include "java/BufferedImage.h"
#include "net/minecraft/src/render/FontRenderer.h"
#include "net/minecraft/src/render/RenderEngine.h"
#include "net/minecraft/src/render/Tessellator.h"
#include "platform/RenderAPI.h"

#include <algorithm>
#include <cstdint>
#include <memory>

namespace
{
// 8x8 pixel maps. Palette:
//   . transparent   y yellow   Y dark yellow   k black    w white
//   r red           R dark red b blue          g green    G dark green
//   o orange        O dark orange p pink       n brown    N dark brown
//   c cyan
const char *const kJoy[8]     = {"..yyyy..", ".yyyyyy.", "yykyykyy", "byyyyyyb",
                                "yykkkkyy", "yykwwkyy", ".yykkyy.", "..yyyy.."};
const char *const kSmile[8]   = {"..yyyy..", ".yyyyyy.", "yykyykyy", "yyyyyyyy",
                                "yykyykyy", "yyykkyyy", ".yyyyyy.", "..yyyy.."};
const char *const kSad[8]     = {"..yyyy..", ".yyyyyy.", "yykyykyy", "yyyyyyyy",
                                "yyykkyyy", "yykyykyy", ".yyyyyy.", "..yyyy.."};
const char *const kWink[8]    = {"..yyyy..", ".yyyyyy.", "yykyykyy", "yyyyyyyy",
                                "yyykyyyy", "yykyykyy", ".yyyyyy.", "..yyyy.."};
const char *const kCool[8]    = {"..yyyy..", ".yyyyyy.", "kkkkkkkk", "kwkkkkwk",
                                "yyyyyyyy", "yyykkyyy", ".yyyyyy.", "..yyyy.."};
const char *const kHeart[8]   = {"........", ".rr..rr.", "rrrrrrrr", "rrrrrrrr",
                                ".rrrrrr.", "..rrrr..", "...rr...", "........"};
const char *const kSkull[8]   = {"..wwww..", ".wwwwww.", "wwkwwkww", "wwkwwkww",
                                "wwwkkwww", ".wwwwww.", "..wwww..", "..w..w.."};
const char *const kFire[8]    = {"....o...", "..o.o...", ".ooOo...", ".oOOo.o.",
                                "ooOOOoo.", "oOOOOOo.", ".oOOOo..", "..ooo..."};
const char *const kStar[8]    = {"...yy...", "...yy...", "yyyyyyyy", ".yyyyyy.",
                                "..yyyy..", ".yy..yy.", "yy....yy", "........"};
const char *const kCreeper[8] = {"........", ".gg..gg.", ".gg..gg.", "..gggg..",
                                "..gggg..", "..g..g..", ".gg..gg.", "........"};
const char *const kDiamond[8] = {"...cc...", "..cccc..", ".cccccc.", "cccccccc",
                                ".cccccc.", "..cccc..", "...cc...", "........"};
const char *const kPoop[8]    = {"...nn...", "..nnnn..", ".nnnnnn.", "nnknnknn",
                                "nnnnnnnn", ".nnkknn.", ".nnnnnn.", "........"};

const std::vector<EmojiRenderer::Emoji> &table()
{
	static const std::vector<EmojiRenderer::Emoji> entries = {
		{"joy", "Joy", kJoy},
		{"smile", "Smile", kSmile},
		{"sad", "Sad", kSad},
		{"wink", "Wink", kWink},
		{"cool", "Cool", kCool},
		{"heart", "Heart", kHeart},
		{"skull", "Skull", kSkull},
		{"fire", "Fire", kFire},
		{"star", "Star", kStar},
		{"creeper", "Creeper", kCreeper},
		{"diamond", "Diamond", kDiamond},
		{"poop", "Poop", kPoop},
	};
	return entries;
}

std::uint32_t paletteColor(char c)
{
	switch (c)
	{
	case 'y': return 0xFFFF55u;
	case 'Y': return 0xFFD800u;
	case 'k': return 0x1E1E1Eu;
	case 'w': return 0xFFFFFFu;
	case 'r': return 0xFF3333u;
	case 'R': return 0xB00000u;
	case 'b': return 0x66AAFFu;
	case 'g': return 0x55CC44u;
	case 'G': return 0x2E7D22u;
	case 'o': return 0xFF9900u;
	case 'O': return 0xD06000u;
	case 'p': return 0xFF99BBu;
	case 'n': return 0xA07040u;
	case 'N': return 0x6B4420u;
	case 'c': return 0x55FFFFu;
	default:  return 0u;
	}
}

constexpr int_t kColumns = 8;
constexpr int_t kTextureWidth = kColumns * EmojiRenderer::ICON_SIZE; // 64
// Power of two so old GL/console style texture rules are satisfied.
constexpr int_t kTextureHeight = 64;

struct Atlas
{
	RenderEngine *engine = nullptr;
	int_t texture = -1;
};

Atlas s_atlas;

int_t ensureAtlas(RenderEngine *engine)
{
	if (engine == nullptr)
		return -1;
	if (s_atlas.engine == engine && s_atlas.texture >= 0 && renderTextureIsValid(s_atlas.texture))
		return s_atlas.texture;

	const int_t count = static_cast<int_t>(table().size());
	const int_t rows = std::max<int_t>(1, (count + kColumns - 1) / kColumns);
	const std::size_t byteCount =
		static_cast<std::size_t>(kTextureWidth) * kTextureHeight * 4u;
	std::unique_ptr<unsigned char[]> pixels(new unsigned char[byteCount]());

	for (int_t index = 0; index < count; ++index)
	{
		const EmojiRenderer::Emoji &emoji = table()[static_cast<std::size_t>(index)];
		const int_t cellX = (index % kColumns) * EmojiRenderer::ICON_SIZE;
		const int_t cellY = (index / kColumns) * EmojiRenderer::ICON_SIZE;
		for (int_t row = 0; row < EmojiRenderer::ICON_SIZE; ++row)
		{
			const char *line = emoji.rows[row];
			for (int_t column = 0; column < EmojiRenderer::ICON_SIZE; ++column)
			{
				const std::uint32_t color = paletteColor(line[column]);
				if (color == 0u)
					continue;
				unsigned char *pixel = pixels.get() +
					(static_cast<std::size_t>(cellY + row) * kTextureWidth + (cellX + column)) * 4u;
				pixel[0] = static_cast<unsigned char>((color >> 16) & 0xFFu);
				pixel[1] = static_cast<unsigned char>((color >> 8) & 0xFFu);
				pixel[2] = static_cast<unsigned char>(color & 0xFFu);
				pixel[3] = 0xFFu;
			}
		}
	}
	(void)rows;

	BufferedImage image(kTextureWidth, kTextureHeight, std::move(pixels));
	const int_t texture = engine->allocateAndSetupTexture(&image);
	if (!renderTextureIsValid(texture))
		return -1;

	s_atlas.engine = engine;
	s_atlas.texture = texture;
	return texture;
}

int_t shadowColor(int_t color)
{
	const int_t a = (color >> 24) & 0xFF;
	if (a == 0)
		return 0;
	const int_t rgb = color & 0xFFFFFF;
	return ((rgb & 0xFCFCFC) >> 2) | (a << 24);
}

void drawSegment(FontRenderer *font, const std::string &segment, int_t x, int_t y, int_t color)
{
	if (font == nullptr || segment.empty())
		return;
	const int_t shadow = shadowColor(color);
	if (shadow != 0)
		font->drawString(segment, x + 1, y + 1, shadow);
	font->drawString(segment, x, y, color);
}

// Parses text into text/emoji runs. Returns the index of the matching shortcode
// at `start` (which must point at ':') or -1.
int_t matchEmoji(const std::string &text, std::size_t start, std::size_t &end)
{
	if (start >= text.size() || text[start] != ':')
		return -1;
	const std::size_t close = text.find(':', start + 1);
	if (close == std::string::npos)
		return -1;
	std::string code = text.substr(start + 1, close - start - 1);
	for (char &c : code)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	const int_t index = EmojiRenderer::findCode(code);
	if (index < 0)
		return -1;
	end = close + 1;
	return index;
}
}

namespace EmojiRenderer
{

const std::vector<Emoji> &emojis()
{
	return table();
}

int_t findCode(const std::string &code)
{
	const std::vector<Emoji> &entries = table();
	for (int_t i = 0; i < static_cast<int_t>(entries.size()); ++i)
	{
		if (code == entries[static_cast<std::size_t>(i)].code)
			return i;
	}
	return -1;
}

void drawIcon(RenderEngine *engine, int_t index, int_t x, int_t y)
{
	const int_t texture = ensureAtlas(engine);
	if (texture < 0 || index < 0)
		return;

	const int_t column = index % kColumns;
	const int_t row = index / kColumns;
	const float_t texW = static_cast<float_t>(kTextureWidth);
	const float_t texH = static_cast<float_t>(kTextureHeight);
	const float_t u0 = static_cast<float_t>(column * ICON_SIZE) / texW;
	const float_t u1 = u0 + static_cast<float_t>(ICON_SIZE) / texW;
	const float_t v0 = static_cast<float_t>(row * ICON_SIZE) / texH;
	const float_t v1 = v0 + static_cast<float_t>(ICON_SIZE) / texH;

	renderBindTexture(texture);
	renderEnable(RenderCapability::Texture2D);
	renderEnable(RenderCapability::Blend);
	renderBlendFunc(RenderBlendFactor::SrcAlpha, RenderBlendFactor::OneMinusSrcAlpha);
	renderColor4f(1.0f, 1.0f, 1.0f, 1.0f);

	Tessellator &t = Tessellator::instance;
	t.startDrawingQuads();
	t.setColorRGBA_F(1.0f, 1.0f, 1.0f, 1.0f);
	t.addVertexWithUV(static_cast<float_t>(x), static_cast<float_t>(y + ICON_SIZE), 0.0, u0, v1);
	t.addVertexWithUV(static_cast<float_t>(x + ICON_SIZE), static_cast<float_t>(y + ICON_SIZE), 0.0, u1, v1);
	t.addVertexWithUV(static_cast<float_t>(x + ICON_SIZE), static_cast<float_t>(y), 0.0, u1, v0);
	t.addVertexWithUV(static_cast<float_t>(x), static_cast<float_t>(y), 0.0, u0, v0);
	t.draw();
}

int_t drawString(RenderEngine *engine, FontRenderer *font, const std::string &text,
                 int_t x, int_t y, int_t color)
{
	if (font == nullptr)
		return x;
	int_t pen = x;
	std::string segment;
	std::size_t i = 0;
	while (i < text.size())
	{
		std::size_t end = 0;
		const int_t index = matchEmoji(text, i, end);
		if (index >= 0)
		{
			if (!segment.empty())
			{
				drawSegment(font, segment, pen, y, color);
				pen += font->getStringWidth(segment);
				segment.clear();
			}
			drawIcon(engine, index, pen, y);
			pen += ICON_ADVANCE;
			i = end;
			continue;
		}
		segment += text[i++];
	}
	if (!segment.empty())
	{
		drawSegment(font, segment, pen, y, color);
		pen += font->getStringWidth(segment);
	}
	return pen;
}

int_t stringWidth(FontRenderer *font, const std::string &text)
{
	if (font == nullptr)
		return 0;
	int_t total = 0;
	std::string segment;
	std::size_t i = 0;
	while (i < text.size())
	{
		std::size_t end = 0;
		const int_t index = matchEmoji(text, i, end);
		if (index >= 0)
		{
			total += font->getStringWidth(segment) + ICON_ADVANCE;
			segment.clear();
			i = end;
			continue;
		}
		segment += text[i++];
	}
	total += font->getStringWidth(segment);
	return total;
}

}
