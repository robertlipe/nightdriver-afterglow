#pragma once

//+--------------------------------------------------------------------------
//
// File:        PatternSerendipity.h
//
// NightDriverStrip - (c) 2018 Plummer's Software LLC.  All Rights Reserved.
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
//
// Description:
//
//   Effect code ported from Aurora to Mesmerizer's draw routines
//   and
//
// History:     May-26-2022         Davepl      Converted from Aurora
//
//---------------------------------------------------------------------------

/*
 * Portions of this code are adapted from "Funky Clouds" by Stefan Petrick:
 * https://gist.github.com/anonymous/876f908333cd95315c35
 *
 * Copyright (c) 2014 Stefan Petrick
 * http://www.stefan-petrick.de/wordpress_beta
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef PatternSpiral_H
#define PatternSpiral_H

class PatternSerendipity : public EffectWithId<PatternSerendipity>
{
  private:

    // Timer stuff (Oszillators)
    struct timer
    {
        unsigned long takt = 0;
        unsigned long lastMillis = 0;
        int count = 0;
        int delta = 1;
        int up = 0;
        int down = 0;
    };

    enum class TimerId : size_t
    {
        X2 = 0,
        Y2 = 1,
        Color = 2,
        X1 = 3,
        Y1 = 4,
        Count = 5
    };

    std::array<timer, static_cast<size_t>(TimerId::Count)> multiTimer{};

    timer& Timer(TimerId id) { return multiTimer[static_cast<size_t>(id)]; }
    const timer& Timer(TimerId id) const { return multiTimer[static_cast<size_t>(id)]; }

    // counts all variables with different speeds linear up and down
    void UpdateTimers()
    {
        const unsigned long now = millis();
        for (auto& t : multiTimer)
        {
            if (t.takt == 0 || t.up <= t.down)
                continue;
            while (now - t.lastMillis >= t.takt)
            {
                t.lastMillis += t.takt;
                t.count += t.delta;
                if (t.count >= t.up)
                {
                    t.count = t.up;
                    t.delta = -1;
                }
                else if (t.count <= t.down)
                {
                    t.count = t.down;
                    t.delta = 1;
                }
            }
        }
    }

  public:

    PatternSerendipity() : EffectWithId<PatternSerendipity>("Serendipity") {}
    PatternSerendipity(const JsonObjectConst& jsonObject) : EffectWithId<PatternSerendipity>(jsonObject) {}

    bool Init(std::vector<std::shared_ptr<GFXBase>>& gfx) override
    {
        if (!LEDStripEffect::Init(gfx))
            return false;

        // set range (up/down), speed (takt=ms between steps) and starting point of all oszillators
        const unsigned long now = millis();
        multiTimer = {{
            { 42, now, 0, 1, MATRIX_WIDTH - 1,  0 }, // x2
            { 55, now, 0, 1, MATRIX_HEIGHT - 1, 0 }, // y2
            {  3, now, 0, 1, 255,               0 }, // color
            { 71, now, 0, 1, MATRIX_WIDTH - 1,  0 }, // x1
            { 89, now, 0, 1, MATRIX_HEIGHT - 1, 0 }, // y1
        }};

        return true;
    }

    void Draw() override
    {
        auto graphics = g();

        // manage the Oszillators
        UpdateTimers();

        // draw just a line defined by 5 oszillators

        graphics->drawLine(
            Timer(TimerId::X1).count,
            Timer(TimerId::Y1).count,
            Timer(TimerId::X2).count,
            Timer(TimerId::Y2).count,
            CRGB(CHSV(static_cast<uint8_t>(Timer(TimerId::Color).count), 255, 255)));

        graphics->BlurFrame(50);

        // increase the contrast
//        graphics->DimAll(252);
        return;
    }
};

#endif
