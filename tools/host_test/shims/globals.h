//+--------------------------------------------------------------------------
//
// File:        globals.h (host test shim)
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

#include <cstdint>

#ifndef MATRIX_WIDTH
#define MATRIX_WIDTH 64
#endif
#ifndef MATRIX_HEIGHT
#define MATRIX_HEIGHT 64
#endif
#ifndef MATRIX_CENTER_X
#define MATRIX_CENTER_X (MATRIX_WIDTH / 2)
#endif
#ifndef MATRIX_CENTER_Y
#define MATRIX_CENTER_Y (MATRIX_HEIGHT / 2)
#endif
#ifndef HEX_RINGS
#define HEX_RINGS 10
#endif
#ifndef NUM_LEDS
#define NUM_LEDS (MATRIX_WIDTH * MATRIX_HEIGHT)
#endif
#ifndef BLACK16
#define BLACK16 static_cast<uint16_t>(0)
#endif

// Property keys used by PatternHex*.h / effect settings.
#ifndef PTY_SPEED
#define PTY_SPEED "speed"
#endif
#ifndef PTY_SIZE
#define PTY_SIZE "size"
#endif
#ifndef PTY_BRIGHTNESS
#define PTY_BRIGHTNESS "brightness"
#endif
#ifndef PTY_COLORS
#define PTY_COLORS "colors"
#endif
#ifndef PTY_PALETTE
#define PTY_PALETTE "palette"
#endif
#ifndef PTY_SPACING
#define PTY_SPACING "spacing"
#endif
#ifndef PTY_REVERSED
#define PTY_REVERSED "reversed"
#endif
#ifndef PTY_MIRRORED
#define PTY_MIRRORED "mirrored"
#endif
#ifndef PTY_SHAPE
#define PTY_SHAPE "shape"
#endif
#ifndef PTY_SCALE
#define PTY_SCALE "scale"
#endif
#ifndef PTY_SEGMENTS
#define PTY_SEGMENTS "segments"
#endif
#ifndef PTY_PATTERN
#define PTY_PATTERN "pattern"
#endif

#ifndef SET_VALUE
#define SET_VALUE(x, v) ((x) = (v))
#endif
#ifndef DECLARE_EFFECT_SETTING_SPECS
#define DECLARE_EFFECT_SETTING_SPECS(name) EffectSettingSpecs name
#endif
#ifndef RETURN_IF_SET
#define RETURN_IF_SET(name, key, var, val) do { if ((name) == (key)) return true; } while (0)
#endif
