#pragma once

#include "mods/IMod.h"

// Renders :shortcode: emojis in chat and adds an emoji picker to the chat
// input. The icons are generated at runtime (see EmojiRenderer); no external
// asset is required.
class EmojiMod : public IMod
{
public:
    EmojiMod() = default;

    std::string getId() const override { return "emojis"; }
    std::string getName() const override { return "Emojis"; }
    std::string getVersion() const override { return "v1.0"; }
    std::string getDescription() const override
    {
        return "Emoji shortcodes in chat (:joy:) plus a picker next to the chat field.";
    }
    std::string getAuthor() const override { return "OptiCraft"; }

    bool isEnabled() const override { return m_enabled; }
    void setEnabled(bool enabled) override { m_enabled = enabled; }

    static bool isActive();

private:
    bool m_enabled = false;
};
