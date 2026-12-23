//+--------------------------------------------------------------------------
//
// File:        ledstripeffect.h (host test shim)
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
//    Minimal host-side shim for LEDStripEffect/GFXBase/EffectWithId built
//    on top of the shared Arduino.h, FastLED.h, ArduinoJson.h, esp_log.h,
//    and soundanalyzer.h shims.
//
//---------------------------------------------------------------------------

#pragma once

#include "Arduino.h"
#include "ArduinoJson.h"
#include "FastLED.h"
#include "esp_log.h"
#include "globals.h"
#include "soundanalyzer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

inline CRGB RandomSaturatedColor()
{
    return CRGB(static_cast<uint8_t>(random(0, 256)),
                static_cast<uint8_t>(random(0, 256)),
                static_cast<uint8_t>(random(0, 256)));
}

#include "interfaces.h"
inline void SettingSpec::FinishAndValidateInitialization() {}
inline SettingSpec::SettingSpec(const char* n, const char* fn, const char* d, SettingType t)
    : Name(n), FriendlyName(fn), Description(d), Type(t) {}
inline SettingSpec::SettingSpec(const char* n, const char* fn, SettingType t)
    : Name(n), FriendlyName(fn), Type(t) {}
inline SettingSpec::SettingSpec(const char* n, const char* fn, const char* d, SettingType t, double minV, double maxV)
    : Name(n), FriendlyName(fn), Description(d), Type(t), MinimumValue(minV), MaximumValue(maxV) {}
inline SettingSpec::SettingSpec(const char* n, const char* fn, SettingType t, double minV, double maxV)
    : Name(n), FriendlyName(fn), Type(t), MinimumValue(minV), MaximumValue(maxV) {}
inline String SettingSpec::TypeName() const { return ""; }

using EffectSettingSpecs = std::vector<SettingSpec>;
#include "effects/matrix/Boid.h"

class HostPatternGFX
{
public:
    int _width = MATRIX_WIDTH;
    int _height = MATRIX_HEIGHT;
    std::vector<CRGB> _backing;
    CRGB* leds = nullptr;
    std::vector<Boid> _boids;
    int _oobCount = 0;
    int _pixelsDrawn = 0;

    HostPatternGFX(int w = MATRIX_WIDTH, int h = MATRIX_HEIGHT)
        : _width(w), _height(h),
          _backing(static_cast<size_t>(w) * h),
          _boids(static_cast<size_t>(std::max(w, h)))
    {
        leds = _backing.data();
    }

    int width() const { return _width; }
    int height() const { return _height; }
    int GetLEDCount() const { return static_cast<int>(_backing.size()); }

    int XY(int x, int y)
    {
        if (x < 0 || x >= _width || y < 0 || y >= _height)
        {
            ++_oobCount;
            std::fprintf(stderr, "OOB XY(%d, %d) on %dx%d\n", x, y, _width, _height);
            std::abort();
        }
        return y * _width + x;
    }

    uint16_t xy(int x, int y) { return static_cast<uint16_t>(XY(x, y)); }

    int mapcos8(uint8_t theta, int lo, int hi) const
    {
        return static_cast<int>(map(static_cast<float>(cos8(theta)), 0.0f, 255.0f, static_cast<float>(lo), static_cast<float>(hi)));
    }

    int mapsin8(uint8_t theta, int lo, int hi) const
    {
        return static_cast<int>(map(static_cast<float>(sin8(theta)), 0.0f, 255.0f, static_cast<float>(lo), static_cast<float>(hi)));
    }

    uint8_t beatcos8(uint16_t bpm, uint8_t lowest = 0, uint8_t highest = 255, uint32_t timebase = 0, uint8_t phase = 0) const
    {
        return ::beatcos8(bpm, lowest, highest, timebase, phase);
    }

    void fillScreen(uint16_t)
    {
        std::fill(_backing.begin(), _backing.end(), CRGB(0, 0, 0));
    }

    void Clear()
    {
        std::fill(_backing.begin(), _backing.end(), CRGB(0, 0, 0));
    }

    void DimAll(uint8_t value)
    {
        for (auto& px : _backing)
            px.nscale8(value);
    }

    void BlurFrame(uint8_t amount)
    {
        DimAll(static_cast<uint8_t>(255 - amount));
    }

    void blurColumns(CRGB*, uint16_t w, uint16_t h, int startRow, uint8_t blurAmount)
    {
        if (startRow < 0)
            startRow = 0;
        for (int x = 0; x < static_cast<int>(w) && x < _width; ++x)
            for (int y = startRow; y < static_cast<int>(h) && y < _height; ++y)
                leds[static_cast<size_t>(y) * _width + x].nscale8(blurAmount);
    }

    void setPixel(int x, int y, const CRGB& c)
    {
        if (x < 0 || x >= _width || y < 0 || y >= _height)
        {
            ++_oobCount;
            return;
        }
        leds[static_cast<size_t>(y) * _width + x] = c;
        ++_pixelsDrawn;
    }

    void drawPixel(int x, int y, const CRGB& c)
    {
        setPixel(x, y, c);
    }

    void drawPixel(int x, int y, uint16_t)
    {
        if (x >= 0 && x < _width && y >= 0 && y < _height)
        {
            leds[static_cast<size_t>(y) * _width + x] = CRGB(255, 255, 255);
            ++_pixelsDrawn;
        }
    }

    void BresenhamLine(int x0, int y0, int x1, int y1, const CRGB& c, bool = false)
    {
        int dx = std::abs(x1 - x0);
        int dy = -std::abs(y1 - y0);
        int sx = x0 < x1 ? 1 : -1;
        int sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        for (;;)
        {
            setPixel(x0, y0, c);
            if (x0 == x1 && y0 == y1)
                break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }

    void drawLine(int x0, int y0, int x1, int y1, const CRGB& c)
    {
        BresenhamLine(x0, y0, x1, y1, c);
    }

    void setPixelsF(float pos, float count, const CRGB& c, bool = false)
    {
        const int start = static_cast<int>(pos);
        const int end = static_cast<int>(pos + count);
        for (int i = start; i <= end; ++i)
        {
            if (i >= 0 && i < static_cast<int>(_backing.size()))
            {
                leds[i] += c;
                ++_pixelsDrawn;
            }
        }
    }

    void DrawSafeCircle(int x0, int y0, int r, uint16_t color)
    {
        if (r < 0)
            return;
        for (int y = y0 - r; y <= y0 + r; ++y)
            for (int x = x0 - r; x <= x0 + r; ++x)
                drawPixel(x, y, color);
    }

    bool IsPalettePaused() const { return false; }

    CRGB ColorFromCurrentPalette(uint8_t index, uint8_t brightness = 255) const
    {
        return ColorFromPalette(RainbowColors_p, index, brightness);
    }

    const CRGBPalette16& GetCurrentPalette() const
    {
        return RainbowColors_p;
    }

    CRGB getPixel(int x, int y) const
    {
        if (x < 0 || x >= _width || y < 0 || y >= _height)
            return CRGB(0, 0, 0);
        return leds[static_cast<size_t>(y) * _width + x];
    }

    CRGB getPixel(int idx) const
    {
        if (idx < 0 || idx >= static_cast<int>(_backing.size()))
            return CRGB(0, 0, 0);
        return leds[idx];
    }

    void fillRectangle(int x0, int y0, int x1, int y1, const CRGB& c)
    {
        for (int y = std::min(y0, y1); y <= std::max(y0, y1); ++y)
            for (int x = std::min(x0, x1); x <= std::max(x0, x1); ++x)
                setPixel(x, y, c);
    }

    void blur2d(CRGB* data, uint16_t w, uint16_t h, uint8_t amount)
    {
        ::blur2d(data, static_cast<uint8_t>(std::min<uint16_t>(w, 255)),
                 static_cast<uint8_t>(std::min<uint16_t>(h, 255)), amount);
    }

    void drawPixelXYF_Wu(float x, float y, const CRGB& c)
    {
        setPixel(static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)), c);
    }

    uint8_t GetNoise() const
    {
        return inoise8(static_cast<uint16_t>(millis() / 10));
    }

    uint8_t GetNoise(int x, int y) const
    {
        return inoise8(static_cast<uint16_t>(x * 20), static_cast<uint16_t>(y * 20));
    }

    void MoveOscillators() {}

    CRGB from16Bit(uint16_t color) const
    {
        return CRGB(static_cast<uint8_t>((color >> 8) & 0xF8),
                    static_cast<uint8_t>((color >> 3) & 0xFC),
                    static_cast<uint8_t>((color << 3) & 0xF8));
    }

    uint16_t to16bit(const CRGB& c) const
    {
        return static_cast<uint16_t>(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3));
    }
};

using GFXBase = HostPatternGFX;

struct HostEffectManager
{
    bool _vuVisible = false;
    bool IsVUVisible() const { return _vuVisible; }
};

struct HostSystem
{
    HostEffectManager _effectManager;
    HostEffectManager& GetEffectManager() { return _effectManager; }
};

inline HostSystem g_hostSystem;
inline HostSystem* g_ptrSystem = &g_hostSystem;
inline HostPatternGFX* g_activeHostGFX = nullptr;

inline int XY(int x, int y)
{
    return g_activeHostGFX ? g_activeHostGFX->XY(x, y) : 0;
}

inline CRGB GetBlackBodyHeatColor(float temp, const CRGB& base = CRGB(255, 160, 40))
{
    CRGB c = base;
    c.nscale8(static_cast<uint8_t>(std::clamp(temp * 255.0f, 0.0f, 255.0f)));
    return c;
}

class LEDStripEffect
{
protected:
    String _name;
    size_t _cLEDs = MATRIX_WIDTH * MATRIX_HEIGHT;
    std::vector<std::shared_ptr<GFXBase>> _GFX;

public:
    explicit LEDStripEffect(const char* name) : _name(name ? name : "") {}
    explicit LEDStripEffect(const JsonObjectConst&) {}
    virtual ~LEDStripEffect() = default;

    virtual bool Init(std::vector<std::shared_ptr<GFXBase>>& gfx)
    {
        _GFX = gfx;
        return true;
    }

    virtual bool RequiresDoubleBuffering() const { return false; }
    virtual size_t DesiredFramesPerSecond() const { return 30; }
    virtual void Start() {}
    virtual void Draw() = 0;
    virtual EffectSettingSpecs* FillSettingSpecs() { return nullptr; }
    virtual bool SerializeToJSON(JsonObject&) { return true; }
    virtual bool SerializeSettingsToJSON(JsonObject&) { return true; }
    virtual bool SetSetting(const String&, const String&) { return false; }

    void fadeAllChannelsToBlackBy(uint8_t amount)
    {
        if (g())
            g()->DimAll(static_cast<uint8_t>(255 - amount));
    }

    void setPixelsF(float pos, float count, const CRGB& c, bool bMerge = false)
    {
        if (g())
            g()->setPixelsF(pos, count, c, bMerge);
    }

    void fillSolidOnAllChannels(const CRGB& c)
    {
        if (g())
            fill_solid(g()->leds, g()->GetLEDCount(), c);
    }

    void setAllOnAllChannels(uint8_t r, uint8_t gr, uint8_t b)
    {
        fillSolidOnAllChannels(CRGB(r, gr, b));
    }

    void setAllOnAllChannels(const CRGB& c)
    {
        fillSolidOnAllChannels(c);
    }

    void setPixelsOnAllChannels(float pos, float count, const CRGB& c, bool bMerge = false)
    {
        setPixelsF(pos, count, c, bMerge);
    }

    void setPixelOnAllChannels(int idx, const CRGB& c)
    {
        if (g() && idx >= 0 && idx < g()->GetLEDCount())
            g()->leds[idx] = c;
    }

    void fadePixelToBlackOnAllChannelsBy(int idx, uint8_t amount)
    {
        if (g() && idx >= 0 && idx < g()->GetLEDCount())
            g()->leds[idx].fadeToBlackBy(amount);
    }

    void setPixel(int idx, const CRGB& c)
    {
        if (g() && idx >= 0 && idx < g()->GetLEDCount())
            g()->leds[idx] = c;
    }

    HostPatternGFX* g() const { return g_activeHostGFX; }
};

template <typename Derived>
class EffectWithId : public LEDStripEffect
{
public:
    using LEDStripEffect::LEDStripEffect;
};

class BeatEffectBase
{
protected:
    float _minElapsed = 0.0f;
    float _maxSpan = 0.0f;

public:
    BeatEffectBase(float minElapsed = 0.0f, float maxSpan = 0.0f)
        : _minElapsed(minElapsed), _maxSpan(maxSpan) {}
    virtual ~BeatEffectBase() = default;

    void ProcessAudio() {}
    virtual void HandleBeat(bool, float, float) {}
};
