#pragma once

//+--------------------------------------------------------------------------
//
// File:        espmpdmagfx.h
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
//   Provides a modern HUB75 GFX implementation using ESP32-HUB75-MatrixPanel-DMA.
//
//---------------------------------------------------------------------------

#include "globals.h"

#if USE_MPDMA_HUB75

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <memory>
#include <vector>
#include "hub75gfx.h"

class ESPMPDMAGFX : public HUB75GFX
{
protected:
    static std::unique_ptr<MatrixPanel_I2S_DMA> driver;
    static std::unique_ptr<CRGB[]> drawBuffer;

public:
    ESPMPDMAGFX(size_t w, size_t h) : HUB75GFX(w, h)
    {
    }

    ~ESPMPDMAGFX() override = default;

    __attribute__((always_inline)) size_t xy(int x, int y) const noexcept override
    {
        if (static_cast<unsigned>(x) < static_cast<unsigned>(_width) &&
            static_cast<unsigned>(y) < static_cast<unsigned>(_height))
            return XY(x, y);
        return 0;
    }

    __attribute__((always_inline)) inline void drawPixel(int16_t x, int16_t y, uint16_t color) override
    {
        if (isValidPixel(x, y))
            leds[xy(x, y)] = from16Bit(color);
    }

    static void InitializeHardware(std::vector<std::shared_ptr<GFXBase>>& devices);

    void SetBrightness(uint8_t amount) override;

    void setRotation(uint8_t r) override;

    void PostProcessFrame(uint16_t localPixelsDrawn, uint16_t wifiPixelsDrawn) override;
};

#endif
