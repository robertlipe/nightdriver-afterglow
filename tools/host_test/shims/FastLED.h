//+--------------------------------------------------------------------------
//
// File:        FastLED.h (host test shim)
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
//    Minimal FastLED color, palette, lib8tion math, and noise shim for host
//    C++26 ASan/UBSan effect testing.
//
//---------------------------------------------------------------------------

#pragma once

#include "Arduino.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

struct CRGB
{
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    constexpr CRGB() = default;
    constexpr CRGB(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_) {}
    constexpr CRGB(uint32_t hex)
        : r(static_cast<uint8_t>((hex >> 16) & 0xFF)),
          g(static_cast<uint8_t>((hex >> 8) & 0xFF)),
          b(static_cast<uint8_t>(hex & 0xFF)) {}

    constexpr bool operator==(const CRGB& o) const = default;
    constexpr uint8_t operator[](size_t i) const { return i == 0 ? r : (i == 1 ? g : b); }
    constexpr uint8_t& operator[](size_t i) { return i == 0 ? r : (i == 1 ? g : b); }

    constexpr CRGB& nscale8(uint8_t scale)
    {
        r = static_cast<uint8_t>((static_cast<uint16_t>(r) * (scale + 1)) >> 8);
        g = static_cast<uint8_t>((static_cast<uint16_t>(g) * (scale + 1)) >> 8);
        b = static_cast<uint8_t>((static_cast<uint16_t>(b) * (scale + 1)) >> 8);
        return *this;
    }

    constexpr CRGB& fadeToBlackBy(uint8_t amount)
    {
        return nscale8(static_cast<uint8_t>(255 - amount));
    }

    constexpr CRGB& operator+=(const CRGB& o)
    {
        r = static_cast<uint8_t>(std::min<int>(255, r + o.r));
        g = static_cast<uint8_t>(std::min<int>(255, g + o.g));
        b = static_cast<uint8_t>(std::min<int>(255, b + o.b));
        return *this;
    }

    constexpr CRGB& operator-=(const CRGB& o)
    {
        r = static_cast<uint8_t>(std::max<int>(0, r - o.r));
        g = static_cast<uint8_t>(std::max<int>(0, g - o.g));
        b = static_cast<uint8_t>(std::max<int>(0, b - o.b));
        return *this;
    }

    static constexpr uint32_t Black = 0x000000;
    static constexpr uint32_t White = 0xFFFFFF;
    static constexpr uint32_t Red = 0xFF0000;
    static constexpr uint32_t Green = 0x00FF00;
    static constexpr uint32_t Blue = 0x0000FF;
    static constexpr uint32_t Yellow = 0xFFFF00;
    static constexpr uint32_t Cyan = 0x00FFFF;
    static constexpr uint32_t Magenta = 0xFF00FF;
    static constexpr uint32_t Orange = 0xFFA500;
    static constexpr uint32_t OrangeRed = 0xFF4500;
    static constexpr uint32_t Purple = 0x800080;
    static constexpr uint32_t Indigo = 0x4B0082;
    static constexpr uint32_t Violet = 0xEE82EE;
    static constexpr uint32_t Gold = 0xFFD700;
    static constexpr uint32_t DeepPink = 0xFF1493;
    static constexpr uint32_t DarkBlue = 0x00008B;
    static constexpr uint32_t LightBlue = 0xADD8E6;
    static constexpr uint32_t Teal = 0x008080;
    static constexpr uint32_t Coral = 0xFF7F50;
    static constexpr uint32_t YellowGreen = 0x9ACD32;
    static constexpr uint32_t Gray = 0x808080;
    static constexpr uint32_t Grey = 0x808080;
};

struct CHSV
{
    uint8_t h = 0;
    uint8_t s = 255;
    uint8_t v = 255;

    constexpr CHSV() = default;
    constexpr CHSV(uint8_t h_, uint8_t s_, uint8_t v_) : h(h_), s(s_), v(v_) {}

    constexpr operator CRGB() const
    {
        return CRGB(h, static_cast<uint8_t>((static_cast<uint16_t>(s) * v) >> 8), v);
    }
};

static constexpr uint8_t HUE_RED = 0;
static constexpr uint8_t HUE_ORANGE = 32;
static constexpr uint8_t HUE_YELLOW = 64;
static constexpr uint8_t HUE_GREEN = 96;
static constexpr uint8_t HUE_AQUA = 128;
static constexpr uint8_t HUE_BLUE = 160;
static constexpr uint8_t HUE_PURPLE = 192;
static constexpr uint8_t HUE_PINK = 224;

enum TBlendType { NOBLEND = 0, LINEARBLEND = 1, LINEARBLEND_NOWRAP = 2 };

struct CRGBPalette16
{
    std::array<CRGB, 16> entries{};
    constexpr CRGBPalette16() = default;
    CRGB& operator[](size_t i) { return entries[i % 16]; }
    const CRGB& operator[](size_t i) const { return entries[i % 16]; }
};

using CRGBPalette256 = std::array<CRGB, 256>;
using TProgmemRGBPalette16 = CRGBPalette16;

inline const CRGBPalette16 RainbowColors_p{};
inline const CRGBPalette16 HeatColors_p{};
inline const CRGBPalette16 PartyColors_p{};
inline const CRGBPalette16 OceanColors_p{};
inline const CRGBPalette16 LavaColors_p{};
inline const CRGBPalette16 CloudColors_p{};
inline const CRGBPalette16 ForestColors_p{};
inline const CRGBPalette16 RainbowStripeColors_p{};

inline CRGB ColorFromPalette(const CRGBPalette16&, uint8_t index, uint8_t brightness = 255, TBlendType = LINEARBLEND)
{
    CRGB c(index, static_cast<uint8_t>(255 - index), static_cast<uint8_t>(index * 3));
    if (brightness < 255)
        c.nscale8(brightness);
    return c;
}

inline CRGB HeatColor(uint8_t temperature)
{
    return CRGB(temperature, static_cast<uint8_t>(temperature >> 1), static_cast<uint8_t>(temperature >> 2));
}

inline uint8_t qadd8(uint8_t a, uint8_t b) { return static_cast<uint8_t>(std::min<int>(255, a + b)); }
inline uint8_t qsub8(uint8_t a, uint8_t b) { return static_cast<uint8_t>(std::max<int>(0, a - b)); }
inline uint8_t scale8(uint8_t i, uint8_t s) { return static_cast<uint8_t>((static_cast<uint16_t>(i) * (s + 1)) >> 8); }
inline uint8_t dim8_video(uint8_t x) { return static_cast<uint8_t>((static_cast<uint16_t>(x) * x) >> 8); }
inline uint8_t random8() { return static_cast<uint8_t>(random(0, 256)); }
inline uint8_t random8(uint8_t lim) { return lim == 0 ? 0 : static_cast<uint8_t>(random(0, lim)); }
inline uint8_t random8(uint8_t lo, uint8_t hi) { return static_cast<uint8_t>(random(lo, hi)); }
inline uint16_t random16() { return static_cast<uint16_t>(random(0, 65536)); }
inline uint16_t random16(uint16_t lim) { return lim == 0 ? 0 : static_cast<uint16_t>(random(0, lim)); }
inline uint16_t random16(uint16_t lo, uint16_t hi) { return static_cast<uint16_t>(random(lo, hi)); }

inline uint8_t sin8(uint8_t x)
{
    return static_cast<uint8_t>(std::clamp(128.0f + 127.0f * std::sinf(x * 0.0245436926f), 0.0f, 255.0f));
}

inline uint8_t cos8(uint8_t x) { return sin8(static_cast<uint8_t>(x + 64)); }

inline uint8_t beatsin8(uint16_t bpm, uint8_t lowest = 0, uint8_t highest = 255, uint32_t timebase = 0, uint8_t phase = 0)
{
    const float t = static_cast<float>(millis() - timebase) * (static_cast<float>(bpm) / 60000.0f);
    const float s = 0.5f + 0.5f * std::sinf((t * 6.2831853f) + (phase * 0.0245436926f));
    return static_cast<uint8_t>(lowest + s * (highest - lowest));
}

inline uint8_t beatcos8(uint16_t bpm, uint8_t lowest = 0, uint8_t highest = 255, uint32_t timebase = 0, uint8_t phase = 0)
{
    return beatsin8(bpm, lowest, highest, timebase, static_cast<uint8_t>(phase + 64));
}

inline uint16_t beatsin16(uint16_t bpm, uint16_t lowest = 0, uint16_t highest = 65535, uint32_t timebase = 0, uint16_t phase = 0)
{
    const float t = static_cast<float>(millis() - timebase) * (static_cast<float>(bpm) / 60000.0f);
    const float s = 0.5f + 0.5f * std::sinf((t * 6.2831853f) + (static_cast<float>(phase) * 9.5873799e-5f));
    return static_cast<uint16_t>(lowest + s * (highest - lowest));
}

inline uint16_t beatcos16(uint16_t bpm, uint16_t lowest = 0, uint16_t highest = 65535, uint32_t timebase = 0, uint16_t phase = 0)
{
    return beatsin16(bpm, lowest, highest, timebase, static_cast<uint16_t>(phase + 16384));
}

inline uint8_t inoise8(uint16_t x, uint16_t y = 0, uint16_t z = 0)
{
    const float v = std::sinf(x * 0.01f) * std::cosf(y * 0.01f) + std::sinf(z * 0.01f);
    return static_cast<uint8_t>(std::clamp(128.0f + 63.0f * v, 0.0f, 255.0f));
}

inline void fill_solid(CRGB* target, int num, const CRGB& color)
{
    for (int i = 0; i < num; ++i)
        target[i] = color;
}

inline void fadeToBlackBy(CRGB* leds, int num, uint8_t fadeBy)
{
    const uint8_t scale = static_cast<uint8_t>(255 - fadeBy);
    for (int i = 0; i < num; ++i)
        leds[i].nscale8(scale);
}

inline void blur1d(CRGB*, uint16_t, uint8_t) {}
inline void blur2d(CRGB*, uint8_t, uint8_t, uint8_t) {}

inline CRGB blend(const CRGB& a, const CRGB& b, uint8_t amountOfB)
{
    const uint16_t inv = static_cast<uint16_t>(255 - amountOfB);
    return CRGB(
        static_cast<uint8_t>((a.r * inv + b.r * amountOfB) / 255),
        static_cast<uint8_t>((a.g * inv + b.g * amountOfB) / 255),
        static_cast<uint8_t>((a.b * inv + b.b * amountOfB) / 255));
}

inline CRGB operator+(const CRGB& a, const CRGB& b)
{
    CRGB res = a;
    res += b;
    return res;
}

inline CRGB& nblend(CRGB& existing, const CRGB& overlay, uint8_t amountOfOverlay)
{
    existing = blend(existing, overlay, amountOfOverlay);
    return existing;
}

inline void hsv2rgb_spectrum(const CHSV& hsv, CRGB& rgb)
{
    rgb = static_cast<CRGB>(hsv);
}

struct HostFastLED
{
    uint8_t getBrightness() const { return 255; }
    void setBrightness(uint8_t) {}
    void show() {}
    void clear() {}
};

inline HostFastLED FastLED;

#ifndef EVERY_N_MILLIS
#define EVERY_N_MILLIS(ms) \
    static unsigned long _every_last_##__LINE__ = 0; \
    if ((millis() - _every_last_##__LINE__) >= static_cast<unsigned long>(ms) && \
        ((_every_last_##__LINE__ = millis()), true))
#endif
#ifndef EVERY_N_SECONDS
#define EVERY_N_SECONDS(s) EVERY_N_MILLIS((s) * 1000UL)
#endif
#ifndef EVERY_N_MILLISECONDS
#define EVERY_N_MILLISECONDS(ms) EVERY_N_MILLIS(ms)
#endif
