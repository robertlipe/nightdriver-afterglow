//+--------------------------------------------------------------------------
//
// File:        systemcontainer.h (host test shim)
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
//---------------------------------------------------------------------------

#pragma once

#include "globals.h"
#include "effectmanager.h"
#include "FastLED.h"

struct HostDeviceConfig
{
    bool ApplyGlobalColors() const { return false; }
    CRGB GlobalColor() const { return CRGB(255, 160, 40); }
    bool Use24HourClock() const { return true; }
    bool ShowSeconds() const { return false; }
    int GetColorTemp() const { return 6500; }
};

struct HostSystem
{
    HostEffectManager _effectManager;
    HostDeviceConfig _deviceConfig;
    HostEffectManager& GetEffectManager() { return _effectManager; }
    HostDeviceConfig& GetDeviceConfig() { return _deviceConfig; }
};

inline HostSystem g_hostSystem;
inline HostSystem* g_ptrSystem = &g_hostSystem;
