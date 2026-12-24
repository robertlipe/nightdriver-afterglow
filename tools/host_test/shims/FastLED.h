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
//    Minimal FastLED external-library shim (color types, palettes, lib8tion
//    math, and noise) for compiling real GFXBase/HexagonGFX and effect
//    headers under host C++26 ASan/UBSan.
//
//---------------------------------------------------------------------------

#pragma once

#include "Arduino.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <random>

using accum88 = uint16_t;
using fract8 = uint8_t;
using fract16 = uint16_t;

struct CRGB
{
    union { uint8_t r; uint8_t red; };
    union { uint8_t g; uint8_t green; };
    union { uint8_t b; uint8_t blue; };

    using HTMLColorCode = uint32_t;

    constexpr CRGB() = default;
    constexpr CRGB(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_) {}
    constexpr CRGB(uint32_t hex)
        : r(static_cast<uint8_t>((hex >> 16) & 0xFF)),
          g(static_cast<uint8_t>((hex >> 8) & 0xFF)),
          b(static_cast<uint8_t>(hex & 0xFF)) {}

    constexpr bool operator==(const CRGB& o) const { return r == o.r && g == o.g && b == o.b; }
    constexpr explicit operator bool() const { return r || g || b; }
    constexpr uint8_t operator[](size_t i) const
    {
        assert(i < 3);
        return i == 0 ? r : (i == 1 ? g : b);
    }
    constexpr uint8_t& operator[](size_t i)
    {
        assert(i < 3);
        return i == 0 ? r : (i == 1 ? g : b);
    }

    constexpr CRGB& nscale8(uint8_t scale)
    {
        r = static_cast<uint8_t>((static_cast<uint16_t>(r) * (scale + 1)) >> 8);
        g = static_cast<uint8_t>((static_cast<uint16_t>(g) * (scale + 1)) >> 8);
        b = static_cast<uint8_t>((static_cast<uint16_t>(b) * (scale + 1)) >> 8);
        return *this;
    }

    constexpr CRGB& nscale8_video(uint8_t scale)
    {
        if (scale == 0)
        {
            r = g = b = 0;
            return *this;
        }
        r = r ? static_cast<uint8_t>(std::max(1, (r * (scale + 1)) >> 8)) : 0;
        g = g ? static_cast<uint8_t>(std::max(1, (g * (scale + 1)) >> 8)) : 0;
        b = b ? static_cast<uint8_t>(std::max(1, (b * (scale + 1)) >> 8)) : 0;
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

    constexpr CRGB& operator|=(const CRGB& o)
    {
        r = std::max(r, o.r);
        g = std::max(g, o.g);
        b = std::max(b, o.b);
        return *this;
    }

    constexpr CRGB& operator%=(uint8_t scale)
    {
        return nscale8_video(scale);
    }

    constexpr uint8_t getLuma() const
    {
        return static_cast<uint8_t>((r * 54 + g * 183 + b * 19) >> 8);
    }

    constexpr CRGB scale8(uint8_t s) const
    {
        CRGB c = *this;
        c.nscale8(s);
        return c;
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
    static constexpr uint32_t DarkGreen = 0x006400;
    static constexpr uint32_t Lime = 0x00FF00;
    static constexpr uint32_t Aqua = 0x00FFFF;
    static constexpr uint32_t Magenta2 = 0xFF00FF;
};

struct CHSV
{
    union { uint8_t h = 0; uint8_t hue; };
    union { uint8_t s = 255; uint8_t sat; };
    union { uint8_t v = 255; uint8_t val; };

    constexpr CHSV() = default;
    constexpr CHSV(uint8_t h_, uint8_t s_, uint8_t v_) : h(h_), s(s_), v(v_) {}

    constexpr operator CRGB() const
    {
        if (v == 0)
            return CRGB(0, 0, 0);
        if (s == 0)
            return CRGB(v, v, v);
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
    CRGBPalette16(const CRGB& c) { entries.fill(c); }
    CRGBPalette16(const CRGB& a, const CRGB& b)
    {
        for (size_t i = 0; i < 16; ++i)
            entries[i] = (i < 8) ? a : b;
    }
    CRGBPalette16(const CRGB& a, const CRGB& b, const CRGB& c)
    {
        for (size_t i = 0; i < 16; ++i)
            entries[i] = (i < 5) ? a : (i < 11 ? b : c);
    }
    CRGBPalette16(const CRGB& a, const CRGB& b, const CRGB& c, const CRGB& d)
    {
        for (size_t i = 0; i < 16; ++i)
            entries[i] = (i < 4) ? a : (i < 8 ? b : (i < 12 ? c : d));
    }
    CRGB& operator[](size_t i)
    {
        assert(i < 16);
        return entries[i];
    }
    const CRGB& operator[](size_t i) const
    {
        assert(i < 16);
        return entries[i];
    }
    bool operator==(const CRGBPalette16& o) const = default;
};

using CRGBPalette256 = std::array<CRGB, 256>;
using TProgmemRGBPalette16 = CRGBPalette16;
using TProgmemRGBGradientPalette_byte = uint8_t;
using TProgmemRGBGradientPalettePtr = const TProgmemRGBGradientPalette_byte*;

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
inline uint8_t scale8_LEAVING_R1_DIRTY(uint8_t i, uint8_t s) { return scale8(i, s); }
inline void cleanup_R1() {}
inline uint8_t triwave8(uint8_t in)
{
    return (in & 0x80) ? static_cast<uint8_t>(255 - ((in & 0x7F) << 1))
                       : static_cast<uint8_t>((in & 0x7F) << 1);
}
inline uint16_t sqrt16(uint32_t x)
{
    return static_cast<uint16_t>(std::sqrt(static_cast<double>(x)));
}
inline void nscale8(CRGB* leds, uint16_t num_leds, uint8_t scale)
{
    for (uint16_t i = 0; i < num_leds; ++i)
        leds[i].nscale8(scale);
}
inline void random16_add_entropy(uint16_t) {}
inline uint8_t map8(uint8_t in, uint8_t rangeStart, uint8_t rangeEnd)
{
    const uint8_t rangeWidth = static_cast<uint8_t>(rangeEnd - rangeStart);
    return static_cast<uint8_t>(rangeStart + scale8(in, rangeWidth));
}
inline uint8_t ease8InOutApprox(uint8_t i)
{
    if (i < 64)
        return static_cast<uint8_t>(i / 2);
    if (i > 191)
        return static_cast<uint8_t>(255 - ((255 - i) / 2));
    return i;
}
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

inline uint8_t beat8(accum88 beats_per_minute, uint32_t timebase = 0)
{
    const float t = static_cast<float>(millis() - timebase) * (static_cast<float>(beats_per_minute) / 60000.0f);
    return static_cast<uint8_t>(static_cast<int>(t * 256.0f) & 0xFF);
}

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

inline int8_t inoise8_raw(uint16_t x, uint16_t y = 0, uint16_t z = 0)
{
    return static_cast<int8_t>(static_cast<int>(inoise8(x, y, z)) - 128);
}

inline void fill_palette(CRGB* leds, uint16_t numToFill, uint8_t startIndex, uint8_t incIndex,
                         const CRGBPalette16& pal, uint8_t brightness = 255, TBlendType blendType = LINEARBLEND)
{
    uint8_t idx = startIndex;
    for (uint16_t i = 0; i < numToFill; ++i)
    {
        leds[i] = ColorFromPalette(pal, idx, brightness, blendType);
        idx = static_cast<uint8_t>(idx + incIndex);
    }
}

inline uint32_t random_range(uint32_t min, uint32_t max)
{
    if (max <= min)
        return min;
    std::uniform_int_distribution<uint32_t> dist(min, max);
    return dist(HostRng());
}

inline int random_range(int min, int max)
{
    if (max <= min)
        return min;
    std::uniform_int_distribution<int> dist(min, max);
    return dist(HostRng());
}

inline float random_range(float min, float max)
{
    if (max <= min)
        return min;
    return fmap(static_cast<float>(random(0, 10000)), 0.0f, 10000.0f, min, max);
}

inline uint16_t inoise16(uint32_t x, uint32_t y = 0, uint32_t z = 0)
{
    const float v = std::sinf((x >> 8) * 0.01f) * std::cosf((y >> 8) * 0.01f) + std::sinf((z >> 8) * 0.01f);
    return static_cast<uint16_t>(std::clamp(32768.0f + 16383.0f * v, 0.0f, 65535.0f));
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
inline void nblendPaletteTowardPalette(CRGBPalette16& current, CRGBPalette16& target, uint8_t = 24)
{
    current = target;
}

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

inline void hsv2rgb_rainbow(const CHSV& hsv, CRGB& rgb)
{
    rgb = static_cast<CRGB>(hsv);
}

inline CHSV rgb2hsv_approximate(const CRGB& rgb)
{
    return CHSV(rgb.r, rgb.g, rgb.b);
}

struct HostLEDController
{
    CRGB* _leds = nullptr;
    size_t _numLeds = 0;
    CRGB* leds() const { return _leds; }
    CRGB& operator[](int i) const { return _leds[i]; }
    int size() const { return static_cast<int>(_numLeds); }
    void showLeds(uint8_t = 255) {}
};

struct HostFastLED
{
    size_t _numLeds = 0;
    CRGB* _leds = nullptr;
    mutable HostLEDController _ctrl;
    size_t size() const { return _numLeds; }
    int count() const { return _numLeds ? 1 : 0; }
    CRGB* leds() const { return _leds; }
    HostLEDController& operator[](int) const
    {
        _ctrl._leds = _leds;
        _ctrl._numLeds = _numLeds;
        return _ctrl;
    }
    uint8_t getBrightness() const { return 255; }
    void setBrightness(uint8_t) {}
    void show() {}
    void showColor(const CRGB&, uint8_t = 255) {}
    void clear(bool = false) {}
};

inline HostFastLED FastLED;

#ifndef _HOST_CONCAT_IMPL
#define _HOST_CONCAT_IMPL(a, b) a##b
#define _HOST_CONCAT(a, b) _HOST_CONCAT_IMPL(a, b)
#endif
#ifndef EVERY_N_MILLIS
#define EVERY_N_MILLIS(ms) \
    static unsigned long _HOST_CONCAT(_every_last_, __LINE__) = 0; \
    if ((millis() - _HOST_CONCAT(_every_last_, __LINE__)) >= static_cast<unsigned long>(ms) && \
        ((_HOST_CONCAT(_every_last_, __LINE__) = millis()), true))
#endif
#ifndef EVERY_N_SECONDS
#define EVERY_N_SECONDS(s) EVERY_N_MILLIS((s) * 1000UL)
#endif
#ifndef EVERY_N_MILLISECONDS
#define EVERY_N_MILLISECONDS(ms) EVERY_N_MILLIS(ms)
#endif
