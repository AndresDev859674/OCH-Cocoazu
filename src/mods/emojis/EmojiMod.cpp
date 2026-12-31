#include "mods/emojis/EmojiMod.h"
#include "mods/ModManager.h"

bool EmojiMod::isActive()
{
    IMod *mod = ModManager::getInstance().getMod("emojis");
    return mod != nullptr && mod->isEnabled();
}
