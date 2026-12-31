#include "platform/ClientPlatformPolicy.h"

#include "net/minecraft/src/core/GameResources.h"
#include "net/minecraft/src/core/GameSettings.h"
#include "pc/CrashHandler.h"
#include "pc/render/PcRenderBackend.h"
#include "platform/PlatformConfig.h"

#include <filesystem>
#include "platform/PlatformConfig.h"

namespace ClientPlatformPolicy
{
int initialWidth()
{
    return 854;
}

int initialHeight()
{
    return 480;
}

std::string minecraftDirectory()
{
    return GameResources::getExeDir() + "/.minecraft";
}

std::vector<std::string> storageRoots()
{
    std::vector<std::string> roots = {minecraftDirectory(), GameResources::getExeDir()};
    std::error_code error;
    const std::filesystem::path volume = std::filesystem::current_path(error).root_path();
    if (!error && !volume.empty())
        roots.push_back(volume.string());
    return roots;
}

bool saveConverterUsesSavesSubdirectory()
{
    return true;
}

void applyGameSettingsDefaults(GameSettings* settings)
{
#if PLATFORM_PC_LEGACY
    if (settings == nullptr)
        return;

    settings->particleSetting = 2;
    settings->ofVoidParticles = false;
    settings->ofWaterParticles = false;
    settings->ofRainSplash = false;
    settings->ofPortalParticles = false;
    settings->ofDrippingWaterLava = false;
    settings->ofWeather = false;
    settings->ofSky = false;
    settings->ofSunMoon = false;
    settings->ofClouds = 3;
#else
    (void)settings;
#endif
}

void preloadStartupTextures(RenderEngine*)
{
}

void releaseWorldEntryAssets(RenderEngine*)
{
}

int panoramaSampleGrid()
{
    // The software rasterizer cannot afford the supersampled panorama.
    if (pcRenderBackendIsSoftware())
        return 1;
    return 8;
}


void reportCrash(const std::string& description)
{
    CrashHandler::Crash(description);
}
}
