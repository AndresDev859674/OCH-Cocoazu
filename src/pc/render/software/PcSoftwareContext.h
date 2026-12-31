#pragma once

#include "platform/PlatformConfig.h"

#if PLATFORM_PC

#include <cstdint>
#include <vector>

struct SDL_Window;

// The software backend renders into its own colour/depth buffers and presents
// them through the SDL window's OpenGL context (a textured full-screen quad),
// so every desktop platform uses the same blit path.
bool pcSoftwareInitialize(SDL_Window* window);
void pcSoftwareShutdown();
bool pcSoftwarePresent();
void pcSoftwareRequestResize();
bool pcSoftwareApplyPendingResize();
bool pcSoftwareGetBackBufferSize(int* width, int* height);

std::vector<std::uint32_t>& pcSoftwareColorBuffer();
std::vector<float>& pcSoftwareDepthBuffer();
int pcSoftwareBufferWidth();
int pcSoftwareBufferHeight();

#endif
