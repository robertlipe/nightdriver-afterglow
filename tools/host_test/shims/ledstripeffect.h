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
//    Thin host-side shim for LEDStripEffect/EffectWithId/BeatEffectBase built
//    on top of the REAL include/gfxbase.h + src/gfxbase.cpp.
//    All drawing primitives (BresenhamLine, drawLine, drawPixelXYF_Wu, DimAll,
//    Caleidoscope*, Move*, Noise, etc.) come directly from src/gfxbase.cpp.
//
//---------------------------------------------------------------------------

#pragma once

#include "globals.h"
#include "ArduinoJson.h"
#include "gfxbase.h"
#include "soundanalyzer.h"
#include "systemcontainer.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <vector>

class HexagonGFX;

#include "effects.h"

#ifndef SET_VALUE
#define SET_VALUE(x, v) ((x) = (v))
#endif
#ifndef DECLARE_EFFECT_SETTING_SPECS
#define DECLARE_EFFECT_SETTING_SPECS(name) EffectSettingSpecs name
#endif
#ifndef RETURN_IF_SET
#define RETURN_IF_SET(name, key, var, val) do { if ((name) == (key)) return true; } while (0)
#endif

inline CRGB RandomSaturatedColor()
{
    return CRGB(static_cast<uint8_t>(random(0, 256)),
                static_cast<uint8_t>(random(0, 256)),
                static_cast<uint8_t>(random(0, 256)));
}

inline CRGB RandomRainbowColor()
{
    return static_cast<CRGB>(CHSV(static_cast<uint8_t>(random(0, 256)), 255, 255));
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

// Minimal backing-buffer subclass of the REAL GFXBase.
// Only provides the hardware pixel array, bounds check, and OOB/write counters.
class HostMatrixGFX : public GFXBase
{
public:
    std::vector<CRGB> _backing;
    int _oobCount = 0;
    int _pixelsDrawn = 0;

    HostMatrixGFX(int w = MATRIX_WIDTH, int h = MATRIX_HEIGHT)
        : GFXBase(w, h), _backing(static_cast<size_t>(w) * h)
    {
        leds = _backing.data();
        _ledcount = _backing.size();
        FastLED._numLeds = _ledcount;
        FastLED._leds = leds;
    }

    uint16_t xy(uint16_t x, uint16_t y) const noexcept override
    {
        if (x >= static_cast<uint16_t>(_width) || y >= static_cast<uint16_t>(_height))
            return static_cast<uint16_t>(_ledcount);
        return static_cast<uint16_t>(y * _width + x);
    }

    void drawPixel(int16_t x, int16_t y, uint16_t color) override
    {
        if (x < 0 || x >= _width || y < 0 || y >= _height)
        {
            ++_oobCount;
            return;
        }
        leds[static_cast<size_t>(y) * _width + x] = from16Bit(color);
        ++_pixelsDrawn;
    }
};

inline HostMatrixGFX* g_activeHostGFX = nullptr;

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
    explicit LEDStripEffect(const String& name) : _name(name) {}
    explicit LEDStripEffect(const JsonObjectConst&) {}
    virtual ~LEDStripEffect() = default;

    virtual bool Init(std::vector<std::shared_ptr<GFXBase>>& gfx)
    {
        _GFX = gfx;
        if (!gfx.empty())
            _cLEDs = gfx[0]->GetLEDCount();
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

    void setPixelsFOnAllChannels(float pos, float count, const CRGB& c, bool bMerge = false)
    {
        setPixelsF(pos, count, c, bMerge);
    }

    virtual CRGB GetBlackBodyHeatColor(float temp) const
    {
        return ::GetBlackBodyHeatColor(temp);
    }

    CRGB GetBlackBodyHeatColor(float temp, const CRGB& base) const
    {
        return ::GetBlackBodyHeatColor(temp, base);
    }

    void setPixelOnAllChannels(int idx, const CRGB& c)
    {
        if (g() && idx >= 0 && static_cast<size_t>(idx) < g()->GetLEDCount())
            g()->leds[idx] = c;
    }

    void fadePixelToBlackOnAllChannelsBy(int idx, uint8_t amount)
    {
        if (g() && idx >= 0 && static_cast<size_t>(idx) < g()->GetLEDCount())
            g()->leds[idx].fadeToBlackBy(amount);
    }

    void setPixel(int idx, const CRGB& c)
    {
        if (g() && idx >= 0 && static_cast<size_t>(idx) < g()->GetLEDCount())
            g()->leds[idx] = c;
    }

    static CRGB ColorFraction(const CRGB colorIn, float fraction)
    {
        CRGB c = colorIn;
        c.nscale8(static_cast<uint8_t>(std::clamp(fraction, 0.0f, 1.0f) * 255.0f));
        return c;
    }

    GFXBase* g(size_t channel = 0) const
    {
        if (channel < _GFX.size())
            return _GFX[channel].get();
        return g_ptrSystem->GetEffectManager().g();
    }

#if HEXAGON
    std::shared_ptr<HexagonGFX> hg() const
    {
        if (!_GFX.empty())
            return std::static_pointer_cast<HexagonGFX>(_GFX[0]);
        return nullptr;
    }
#endif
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
