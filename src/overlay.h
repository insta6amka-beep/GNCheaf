#pragma once
#include <windows.h>
#include <atomic>
#include "settings.h"

extern std::atomic<bool> g_MenuOpen;

bool Overlay_Init();
void Overlay_Shutdown();
