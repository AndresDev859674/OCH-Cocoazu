#include "platform/ClientPlatformPolicy.h"

#include "net/minecraft/src/core/GameResources.h"
#include "pc/CrashHandler.h"
#include "wii/gx_wii.h"

namespace ClientPlatformPolicy
{
int initialWidth()
{
    return wiigl_width();
}

int initialHeight()
{
    return wiigl_height();
}

std::string minecraftDirectory()
{
    return GameResources::getExeDir() + "/.minecraft";
}

std::vector<std::string> storageRoots()
{
    return {minecraftDirectory(), "sd:/", "usb:/", "usb2:/", "usb3:/", "usb4:/", "carda:/", "cardb:/"};
}

bool saveConverterUsesSavesSubdirectory()
{
    return true;
}

void applyGameSettingsDefaults(GameSettings*)
{
}

void preloadStartupTextures(RenderEngine*)
{
}

void releaseWorldEntryAssets(RenderEngine*)
{
}

int panoramaSampleGrid()
{
    return 8;
}


void reportCrash(const std::string& description)
{
    CrashHandler::Crash(description);
}
}
