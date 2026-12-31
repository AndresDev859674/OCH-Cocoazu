#pragma once

#include "net/minecraft/src/gui/GuiSelectWorld.h"
#include "LegacyOptionsLayout.h"
#include "LegacyOptionsPanel.h"

class LegacyPlayGameScreen : public GuiSelectWorld
{
public:
    explicit LegacyPlayGameScreen(GuiScreen *parent);

    void initGui() override;
    void updateScreen() override;
    void drawScreen(int_t mouseX, int_t mouseY, float_t partialTick) override;
    void handleMouseInput() override;
    void mouseClicked(int_t x, int_t y, int_t button) override;

protected:
    bool usesSpecializedMenuNavigation() const override { return true; }
    void actionPerformed(GuiButton *button) override;
    void keyTyped(char_t c, int_t key) override;

private:
    // Legacy Console Edition "Play Game" tabs.
    enum class PlayTab { Load = 0, Create = 1, Join = 2 };

    void setTab(PlayTab newTab);
    void cycleTab(int_t direction);
    void tabRect(int_t index, int_t &x, int_t &y, int_t &w, int_t &h) const;
    int_t tabAt(int_t mouseX, int_t mouseY) const;
    void drawTabs();
    void rebuildButtons();
    void drawLegacyScene(float_t partialTick);
    void drawEntryIcons();
    void drawScrollIndicators();
    void drawMenuControlHints();
    void syncSelectedButton();
    void activateSelection();
    void selectControl(int_t index);
    void moveSelection(int_t direction);
    int_t selectedWorldIndex() const;
    void requestDeleteSelectedWorld();
    int_t maxVisibleWorlds() const;
    int_t maxPage() const;

    LegacyOptionsLayout layout;
    LegacyOptionsPanel panelRenderer;
    PlayTab tab = PlayTab::Load;
    int_t page;
    int_t firstWorldIndex;
    int_t visibleWorldCount;
    int_t selectedControlIndex;
    int_t hoveredControlIndex;
    int_t tutorialMessageTicks;
    std::string tutorialMessage;
    int_t lastMouseX;
    int_t lastMouseY;
    bool panoramaAvailable;
};
