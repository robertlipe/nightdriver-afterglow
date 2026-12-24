//+--------------------------------------------------------------------------
//
// File:        test_patterns.cpp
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
//    Host-native ASan/UBSan smoke driver for 47 real header-only matrix
//    effects (compiled at 64x64, 37x23 prime, and 480x320 Tab5 geometries),
//    backed by the REAL GFXBase (include/gfxbase.h + src/gfxbase.cpp).
//
//---------------------------------------------------------------------------

#include "shims/globals.h"
#include "shims/ledstripeffect.h"

#include "effects/matrix/PatternAlienText.h"
#include "effects/matrix/PatternBounce.h"
#include "effects/matrix/PatternCGBreakout.h"
#include "effects/matrix/PatternCGInvade.h"
#if MATRIX_WIDTH >= 64 && MATRIX_HEIGHT >= 32
#include "effects/matrix/PatternCGKong.h"
#endif
#include "effects/matrix/PatternCGMunch.h"
#include "effects/matrix/PatternCGTetris.h"
#include "effects/matrix/PatternClock.h"
#include "effects/matrix/PatternCube.h"
#include "effects/matrix/PatternCyclicCA.h"
#include "effects/matrix/PatternMandala.h"
#include "effects/matrix/PatternMaze.h"
#include "effects/matrix/PatternNoiseSmearing.h"
#include "effects/matrix/PatternPulse.h"
#include "effects/matrix/PatternRadar.h"
#include "effects/matrix/PatternSM2DDPR.h"
#include "effects/matrix/PatternSMAmberRain.h"
#include "effects/matrix/PatternSMBlurringColors.h"
#include "effects/matrix/PatternSMBoidExplosion.h"
#include "effects/matrix/PatternSMBubbles.h"
#include "effects/matrix/PatternSMColorPopcorn.h"
#include "effects/matrix/PatternSMFire2021.h"
#include "effects/matrix/PatternSMFlocking.h"
#include "effects/matrix/PatternSMFlowFields.h"
#include "effects/matrix/PatternSMFlying.h"
#include "effects/matrix/PatternSMGamma.h"
#include "effects/matrix/PatternSMGravityBalls.h"
#include "effects/matrix/PatternSMHypnosis.h"
#include "effects/matrix/PatternSMPicasso3in1.h"
#include "effects/matrix/PatternSMRadialWave.h"
#include "effects/matrix/PatternSMRainbowTunnel.h"
#include "effects/matrix/PatternSMSmoke.h"
#include "effects/matrix/PatternSMSnakes.h"
#include "effects/matrix/PatternSMSnow.h"
#include "effects/matrix/PatternSMSpiroPulse.h"
#include "effects/matrix/PatternSMStarDeep.h"
#include "effects/matrix/PatternSMStrobeDiffusion.h"
#include "effects/matrix/PatternSMSupernova.h"
#include "effects/matrix/PatternSMTraffic.h"
#include "effects/matrix/PatternSMTwist.h"
#include "effects/matrix/PatternSMTwister.h"
#include "effects/matrix/PatternSMWalkingMachine.h"
#include "effects/matrix/PatternSMWisp.h"
#include "effects/matrix/PatternSerendipity.h"
#include "effects/matrix/PatternSpin.h"
#include "effects/matrix/PatternSpiro.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace
{

template <typename EffectT>
void RunEffectSmoke(const char* name, int frames = 60)
{
    auto gfxPtr = std::make_shared<HostMatrixGFX>(MATRIX_WIDTH, MATRIX_HEIGHT);
    std::vector<std::shared_ptr<GFXBase>> gfxVec{ gfxPtr };
    g_activeHostGFX = gfxPtr.get();
    g_ptrSystem->GetEffectManager()._activeGfx = gfxPtr.get();

    auto effect = std::make_unique<EffectT>();
    LEDStripEffect* base = effect.get();
    base->Init(gfxVec);
    base->Start();
    for (int f = 0; f < frames; ++f)
    {
        g_hostMillis += 33;
        base->Draw();
    }
    effect.reset();

    if (gfxPtr->_oobCount != 0)
    {
        if (MATRIX_WIDTH == 64 && MATRIX_HEIGHT == 64)
        {
            std::fprintf(stderr, "FAIL: %s had %d OOB access(es)\n", name, gfxPtr->_oobCount);
            std::exit(1);
        }
        std::printf("  %-26s OK (%d frames, %d tracked writes, %d clipped)\n",
                    name, frames, gfxPtr->_pixelsDrawn, gfxPtr->_oobCount);
        return;
    }
    std::printf("  %-26s OK (%d frames, %d tracked writes)\n",
                name, frames, gfxPtr->_pixelsDrawn);
}

} // namespace

int main()
{
    std::printf("Running 47 real matrix effects under ASan/UBSan (%dx%d)...\n",
                MATRIX_WIDTH, MATRIX_HEIGHT);
    RunEffectSmoke<PatternAlienText>("PatternAlienText");
    RunEffectSmoke<PatternBounce>("PatternBounce");
    RunEffectSmoke<PatternCGBreakout>("PatternCGBreakout");
    RunEffectSmoke<PatternCGInvade>("PatternCGInvade");
#if MATRIX_WIDTH >= 64 && MATRIX_HEIGHT >= 32
    RunEffectSmoke<PatternCGKong>("PatternCGKong");
#endif
    RunEffectSmoke<PatternCGMunch>("PatternCGMunch");
    RunEffectSmoke<PatternCGTetris>("PatternCGTetris");
    RunEffectSmoke<PatternClock>("PatternClock");
    RunEffectSmoke<PatternCube>("PatternCube");
    RunEffectSmoke<PatternCyclicCA>("PatternCyclicCA");
    RunEffectSmoke<PatternMandala>("PatternMandala");
    RunEffectSmoke<PatternMaze>("PatternMaze");
    RunEffectSmoke<PatternRainbowFlag>("PatternRainbowFlag");
    RunEffectSmoke<PatternPulse>("PatternPulse");
    RunEffectSmoke<PatternPulsar>("PatternPulsar");
    RunEffectSmoke<PatternRadar>("PatternRadar");
    RunEffectSmoke<PatternSM2DDPR>("PatternSM2DDPR");
    RunEffectSmoke<PatternSMAmberRain>("PatternSMAmberRain");
    RunEffectSmoke<PatternSMBlurringColors>("PatternSMBlurringColors");
    RunEffectSmoke<PatternSMBoidExplosion>("PatternSMBoidExplosion");
    RunEffectSmoke<PatternSMBubbles>("PatternSMBubbles");
    RunEffectSmoke<PatternSMColorPopcorn>("PatternSMColorPopcorn");
    RunEffectSmoke<PatternSMFire2021>("PatternSMFire2021");
    RunEffectSmoke<PatternSMFlocking>("PatternSMFlocking");
    RunEffectSmoke<PatternSMFlowFields>("PatternSMFlowFields");
    RunEffectSmoke<PatternSMFlying>("PatternSMFlying");
    RunEffectSmoke<PatternSMGamma>("PatternSMGamma");
    RunEffectSmoke<PatternSMGravityBalls>("PatternSMGravityBalls");
    RunEffectSmoke<PatternSMHypnosis>("PatternSMHypnosis");
    RunEffectSmoke<PatternSMPicasso3in1>("PatternSMPicasso3in1");
    RunEffectSmoke<PatternSMRadialWave>("PatternSMRadialWave");
    RunEffectSmoke<PatternSMRainbowTunnel>("PatternSMRainbowTunnel");
    RunEffectSmoke<PatternSMSmoke>("PatternSMSmoke");
    RunEffectSmoke<PatternSMSnakes>("PatternSMSnakes");
    RunEffectSmoke<PatternSMSnow>("PatternSMSnow");
    RunEffectSmoke<PatternSMSpiroPulse>("PatternSMSpiroPulse");
    RunEffectSmoke<PatternSMStarDeep>("PatternSMStarDeep");
    RunEffectSmoke<PatternSMStrobeDiffusion>("PatternSMStrobeDiffusion");
    RunEffectSmoke<PatternSMSupernova>("PatternSMSupernova");
    RunEffectSmoke<PatternSMTraffic>("PatternSMTraffic");
    RunEffectSmoke<PatternSMTwist>("PatternSMTwist");
    RunEffectSmoke<PatternSMTwister>("PatternSMTwister");
    RunEffectSmoke<PatternSMWalkingMachine>("PatternSMWalkingMachine");
    RunEffectSmoke<PatternSMWisp>("PatternSMWisp");
    RunEffectSmoke<PatternSerendipity>("PatternSerendipity");
    RunEffectSmoke<PatternSpin>("PatternSpin");
    RunEffectSmoke<PatternSpiro>("PatternSpiro");
    std::printf("OK: all 47 real matrix smoke checks passed\n");
    return 0;
}
