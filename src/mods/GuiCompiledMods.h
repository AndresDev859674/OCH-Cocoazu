#pragma once

#include "gui/GuiScreen.h"
#include "ModManager.h"

class GuiButton;
class GuiSlotCompiledMods;
class FontRenderer;

// Registry of the mods compiled into the game binary: each one can be added to
// or removed from the active mod list at runtime (see c770c3d / 1ed2bf1).
class GuiCompiledMods : public GuiScreen
{
public:
    explicit GuiCompiledMods(GuiScreen *parent);
    ~GuiCompiledMods() override;

    void initGui() override;
    void actionPerformed(GuiButton *button) override;
    void drawScreen(int_t mouseX, int_t mouseY, float_t partialTick) override;
    void keyTyped(char_t c, int_t key) override;
    void handleSpecializedMenuInput() override;
    bool allowsPlatformPointerInput() const override { return true; }

    FontRenderer *getFont() { return fontRenderer; }
    const std::vector<CompiledModInfo> &getCompiledMods() const { return compiledMods; }
    int_t getSelectedIndex() const { return selectedIndex; }
    void selectIndex(int_t index);
    void addSelectedMod();
    void removeSelectedMod();

protected:
    bool usesSpecializedMenuNavigation() const override;

private:
    GuiScreen *parentScreen;
    GuiSlotCompiledMods *slotList = nullptr;
    std::vector<CompiledModInfo> compiledMods;
    int_t selectedIndex = -1;
    GuiButton *addButton = nullptr;
    bool openLatch = true;

    friend class GuiSlotCompiledMods;
};
