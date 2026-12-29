#pragma once

#include <SDL3/SDL_stdinc.h>

#include <string>

void setGlProbePackageRoot(const std::wstring& packageRoot);
int SDLCALL runGlProbe(int argc, char** argv);
