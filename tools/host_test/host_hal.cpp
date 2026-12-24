//+--------------------------------------------------------------------------
//
// File:        host_hal.cpp
//
// NightDriverStrip - (c) 2026 Robert Lipe.  All Rights Reserved.
//
// This file is part of the NightDriver software project.
//
//    NightDriver is free software: you can redistribute it and/or modify
//    it under the terms of the GNU General Public License as published by
//    the Free Software Foundation, either version 3 of the License, or
//    (at your option) any later version.
//
//    NightDriver is distributed in the hope that it will be useful,
//    but WITHOUT ANY WARRANTY; without even the implied warranty of
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//    GNU General Public License for more details.
//
//    You should have received a copy of the GNU General Public License
//    along with Nightdriver.  It is normally found in copying.txt
//    If not, see <https://www.gnu.org/licenses/>.
//
// Description:
//
//    Minimal hardware-abstraction stubs for WS281xGFX so the real
//    src/gfxbase.cpp and src/gfxhex.cpp link and run natively on host.
//
//---------------------------------------------------------------------------

#include "globals.h"
#include "ws281xgfx.h"

#include <vector>

namespace
{
    std::vector<std::vector<CRGB>> g_hostLedBuffers;
}

WS281xGFX::WS281xGFX(size_t w, size_t h) : GFXBase(static_cast<int>(w), static_cast<int>(h))
{
    g_hostLedBuffers.emplace_back(w * h);
    leds = g_hostLedBuffers.back().data();
    _ledcount = w * h;
}

WS281xGFX::~WS281xGFX() = default;

void WS281xGFX::AddLEDs(std::vector<std::shared_ptr<GFXBase>>&) {}
void WS281xGFX::InitializeHardware(std::vector<std::shared_ptr<GFXBase>>&) {}
void WS281xGFX::PostProcessFrame(uint16_t, uint16_t) {}

void Logger::Logf(LogLevel, const char*, const char*, ...) {}

extern const TProgmemRGBPalette16 HeatColors2_p{};
