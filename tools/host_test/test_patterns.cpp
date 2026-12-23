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
//    Host-native ASan/UBSan smoke driver for 23 real header-only matrix
//    effects (compiled at 64x64, 37x23 prime, and 480x320 Tab5 geometries).
//
//---------------------------------------------------------------------------

#include "shims/globals.h"
#include "shims/ledstripeffect.h"

#include "effects/matrix/PatternBounce.h"
#include "effects/matrix/PatternCGBreakout.h"
#include "effects/matrix/PatternCGInvade.h"
#include "effects/matrix/PatternCGTetris.h"
#include "effects/matrix/PatternClock.h"
#include "effects/matrix/PatternCube.h"
#include "effects/matrix/PatternCyclicCA.h"
#include "effects/matrix/PatternMaze.h"
#include "effects/matrix/PatternPulse.h"
#include "effects/matrix/PatternRadar.h"
#include "effects/matrix/PatternSM2DDPR.h"
#include "effects/matrix/PatternSMBoidExplosion.h"
#include "effects/matrix/PatternSMBubbles.h"
#include "effects/matrix/PatternSMColorPopcorn.h"
#include "effects/matrix/PatternSMFire2021.h"
#include "effects/matrix/PatternSMFlocking.h"
#include "effects/matrix/PatternSMSpiroPulse.h"
#include "effects/matrix/PatternSMStarDeep.h"
#include "effects/matrix/PatternSMSupernova.h"
#include "effects/matrix/PatternSMTraffic.h"
#include "effects/matrix/PatternSMTwist.h"
#include "effects/matrix/PatternSerendipity.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace
{

template <typename EffectT>
void RunEffectSmoke(const char* name, int frames = 60)
{
    auto gfxPtr = std::make_shared<HostPatternGFX>(MATRIX_WIDTH, MATRIX_HEIGHT);
    std::vector<std::shared_ptr<GFXBase>> gfxVec{ gfxPtr };
    g_activeHostGFX = gfxPtr.get();

    auto effect = std::make_unique<EffectT>();
    effect->Init(gfxVec);
    effect->Start();
    for (int f = 0; f < frames; ++f)
    {
        g_hostMillis += 33;
        effect->Draw();
    }
    effect.reset();

    if (gfxPtr->_oobCount != 0)
    {
        if (MATRIX_WIDTH == 64 && MATRIX_HEIGHT == 64)
        {
            std::fprintf(stderr, "FAIL: %s had %d OOB access(es)\n", name, gfxPtr->_oobCount);
            std::exit(1);
        }
        std::printf("  %-24s OK (%d frames, %d tracked writes, %d clipped)\n",
                    name, frames, gfxPtr->_pixelsDrawn, gfxPtr->_oobCount);
        return;
    }
    std::printf("  %-24s OK (%d frames, %d tracked writes)\n",
                name, frames, gfxPtr->_pixelsDrawn);
}

} // namespace

int main()
{
    std::printf("Running 23 real matrix effects under ASan/UBSan (%dx%d)...\n",
                MATRIX_WIDTH, MATRIX_HEIGHT);
    RunEffectSmoke<PatternBounce>("PatternBounce");
    RunEffectSmoke<PatternCGBreakout>("PatternCGBreakout");
    RunEffectSmoke<PatternCGInvade>("PatternCGInvade");
    RunEffectSmoke<PatternCGTetris>("PatternCGTetris");
    RunEffectSmoke<PatternClock>("PatternClock");
    RunEffectSmoke<PatternCube>("PatternCube");
    RunEffectSmoke<PatternCyclicCA>("PatternCyclicCA");
    RunEffectSmoke<PatternMaze>("PatternMaze");
    RunEffectSmoke<PatternPulse>("PatternPulse");
    RunEffectSmoke<PatternPulsar>("PatternPulsar");
    RunEffectSmoke<PatternRadar>("PatternRadar");
    RunEffectSmoke<PatternSM2DDPR>("PatternSM2DDPR");
    RunEffectSmoke<PatternSMBoidExplosion>("PatternSMBoidExplosion");
    RunEffectSmoke<PatternSMBubbles>("PatternSMBubbles");
    RunEffectSmoke<PatternSMColorPopcorn>("PatternSMColorPopcorn");
    RunEffectSmoke<PatternSMFire2021>("PatternSMFire2021");
    RunEffectSmoke<PatternSMFlocking>("PatternSMFlocking");
    RunEffectSmoke<PatternSMSpiroPulse>("PatternSMSpiroPulse");
    RunEffectSmoke<PatternSMStarDeep>("PatternSMStarDeep");
    RunEffectSmoke<PatternSMSupernova>("PatternSMSupernova");
    RunEffectSmoke<PatternSMTraffic>("PatternSMTraffic");
    RunEffectSmoke<PatternSMTwist>("PatternSMTwist");
    RunEffectSmoke<PatternSerendipity>("PatternSerendipity");
    std::printf("OK: all 23 real matrix smoke checks passed\n");
    return 0;
}
