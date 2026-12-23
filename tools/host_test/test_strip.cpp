//+--------------------------------------------------------------------------
//
// File:        test_strip.cpp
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
//    Host-native ASan/UBSan smoke driver for real header-only strip effects.
//
//---------------------------------------------------------------------------

#define MATRIX_WIDTH 144
#define MATRIX_HEIGHT 1

#include "globals.h"
#include "ledstripeffect.h"

#include "effects/strip/bouncingballeffect.h"
#include "effects/strip/snakeeffect.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

// Minimal definitions for AppTime/g_Values referenced by strip effects.
CAppTime::CAppTime() {}
Values g_Values;
double CAppTime::FrameStartTime() const { return static_cast<double>(millis()) / 1000.0; }

namespace
{

template <typename EffectT, typename... Args>
void RunStripSmoke(const char* name, int frames, Args&&... args)
{
    auto strip = std::make_shared<HostPatternGFX>(MATRIX_WIDTH, MATRIX_HEIGHT);
    std::vector<std::shared_ptr<GFXBase>> gfxVec{ strip };
    g_activeHostGFX = strip.get();

    auto effect = std::make_unique<EffectT>(std::forward<Args>(args)...);
    effect->Init(gfxVec);
    effect->Start();
    for (int f = 0; f < frames; ++f)
    {
        g_hostMillis += 33;
        effect->Draw();
    }
    effect.reset();

    if (strip->_oobCount != 0)
    {
        std::fprintf(stderr, "FAIL: %s had %d OOB access(es)\n", name, strip->_oobCount);
        std::exit(1);
    }
    std::printf("  %-20s OK (%d px, %d frames, %d pixel writes)\n",
                name, strip->GetLEDCount(), frames, strip->_pixelsDrawn);
}

} // namespace

int main()
{
    std::printf("Running real strip effects under ASan/UBSan (%d px)...\n", MATRIX_WIDTH);
    RunStripSmoke<BouncingBallEffect>("BouncingBallEffect", 60, 4, true, false, 5);
    RunStripSmoke<SnakeEffect>("SnakeEffect", 60, "Snake", 144, 10);
    std::printf("OK: all real strip smoke checks passed\n");
    return 0;
}
