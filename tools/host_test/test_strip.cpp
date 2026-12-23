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
//    Host-native ASan/UBSan smoke driver for real header-only strip effects,
//    backed by the REAL GFXBase (include/gfxbase.h + src/gfxbase.cpp).
//
//---------------------------------------------------------------------------

#define MATRIX_WIDTH 144
#define MATRIX_HEIGHT 1

#include "globals.h"
#include "ledstripeffect.h"

#include "effects/strip/bouncingballeffect.h"
#include "effects/strip/doublepaletteeffect.h"
#include "effects/strip/faneffects.h"
#include "effects/strip/fireeffect.h"
#include "effects/strip/meteoreffect.h"
#include "effects/strip/paletteeffect.h"
#include "effects/strip/particles.h"
#include "effects/strip/snakeeffect.h"
#include "effects/strip/stareffect.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

// Minimal definitions for AppTime/g_Values referenced by strip effects.
CAppTime::CAppTime() {}
Values g_Values;
double CAppTime::FrameStartTime() const { return static_cast<double>(millis()) / 1000.0; }
double CAppTime::LastFrameTime() const { return 0.033; }
extern const int g_aRingSizeTable[] = { 1, 8, 12, 16, 24, 32, 48, 64 };

namespace
{

template <typename EffectT, typename... Args>
void RunStripSmoke(const char* name, int frames, Args&&... args)
{
    auto strip = std::make_shared<HostMatrixGFX>(MATRIX_WIDTH, MATRIX_HEIGHT);
    std::vector<std::shared_ptr<GFXBase>> gfxVec{ strip };
    g_activeHostGFX = strip.get();
    g_ptrSystem->GetEffectManager()._activeGfx = strip.get();

    auto effect = std::make_unique<EffectT>(std::forward<Args>(args)...);
    LEDStripEffect* base = effect.get();
    base->Init(gfxVec);
    base->Start();
    for (int f = 0; f < frames; ++f)
    {
        g_hostMillis += 33;
        base->Draw();
    }
    effect.reset();

    if (strip->_oobCount != 0)
    {
        std::fprintf(stderr, "FAIL: %s had %d OOB access(es)\n", name, strip->_oobCount);
        std::exit(1);
    }
    size_t lit = 0;
    for (size_t i = 0; i < strip->GetLEDCount(); ++i)
        if (strip->leds[i])
            ++lit;
    std::printf("  %-28s OK (%zu px, %d frames, %zu lit)\n",
                name, strip->GetLEDCount(), frames, lit);
}

} // namespace

int main()
{
    std::printf("Running 22 real strip effects under ASan/UBSan (%d px)...\n", MATRIX_WIDTH);
    RunStripSmoke<BouncingBallEffect>("BouncingBallEffect", 60, 4, true, false, 5);
    RunStripSmoke<SnakeEffect>("SnakeEffect", 60, "Snake", 144, 10);
    RunStripSmoke<DoublePaletteEffect>("DoublePaletteEffect", 60);
    RunStripSmoke<PaletteEffect>("PaletteEffect", 60, RainbowColors_p, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, LINEARBLEND, true, 1.0f);
    RunStripSmoke<MeteorEffect>("MeteorEffect", 60, 4, 4, 3, 0.2f, 0.5f);
    RunStripSmoke<FireEffect>("FireEffect", 60, "Fire", 144, 1, 20, 100, 3, 4);
    RunStripSmoke<ClassicFireEffect>("ClassicFireEffect", 60, false, false, 5);
    RunStripSmoke<SmoothFireEffect>("SmoothFireEffect", 60, true);
    RunStripSmoke<StarEffect<Star>>("StarEffect<Star>", 60, "Stars", RainbowColors_p, 1.0f);
    RunStripSmoke<StarEffect<QuietStar>>("StarEffect<QuietStar>", 60, "QuietStars", RainbowColors_p, 1.0f);
    RunStripSmoke<StarEffect<BubblyStar>>("StarEffect<BubblyStar>", 60, "BubblyStars", RainbowColors_p, 1.0f);
    RunStripSmoke<StarEffect<ColorCycleStar>>("StarEffect<ColorCycleStar>", 60, "CycleStars", RainbowColors_p, 1.0f);
    RunStripSmoke<TwinkleStarEffect>("TwinkleStarEffect", 60);
    RunStripSmoke<EmptyEffect>("EmptyEffect", 60, "Empty");
    RunStripSmoke<TapeReelEffect>("TapeReelEffect", 60, String("TapeReel"));
    RunStripSmoke<PaletteReelEffect>("PaletteReelEffect", 60, String("PaletteReel"));
    RunStripSmoke<PaletteSpinEffect>("PaletteSpinEffect", 60, String("PaletteSpin"), RainbowColors_p, true, 0.5f);
    RunStripSmoke<ColorCycleEffect>("ColorCycleEffect", 60);
    RunStripSmoke<RGBRollAround>("RGBRollAround", 60, "RGBRollAround");
    RunStripSmoke<HueTest>("HueTest", 60, "HueTest");
    RunStripSmoke<RingTestEffect>("RingTestEffect", 60);
    RunStripSmoke<LanternEffect>("LanternEffect", 60);
    std::printf("OK: all 22 real strip smoke checks passed\n");
    return 0;
}
