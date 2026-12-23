//+--------------------------------------------------------------------------
//
// File:        test_hex.cpp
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
//    Host-native ASan/UBSan smoke driver for 20 real header-only hex effects.
//
//---------------------------------------------------------------------------

#define HEXAGON 1

#include "shims/globals.h"
#include "shims/ledstripeffect.h"
#include "shims/gfxhex.h"

#include "effects/hex/PatternHex3D.h"
#include "effects/hex/PatternHexAnt.h"
#include "effects/hex/PatternHexBlackHole.h"
#include "effects/hex/PatternHexBoids.h"
#include "effects/hex/PatternHexClock.h"
#include "effects/hex/PatternHexFireworks.h"
#include "effects/hex/PatternHexGeometry.h"
#include "effects/hex/PatternHexKaleidoscope.h"
#include "effects/hex/PatternHexLife.h"
#include "effects/hex/PatternHexLiquid.h"
#include "effects/hex/PatternHexMath.h"
#include "effects/hex/PatternHexMaze.h"
#include "effects/hex/PatternHexPulse.h"
#include "effects/hex/PatternHexRadar.h"
#include "effects/hex/PatternHexRipple.h"
#include "effects/hex/PatternHexSnowflake.h"
#include "effects/hex/PatternHexSpiderweb.h"
#include "effects/hex/PatternHexTesla.h"
#include "effects/hex/PatternHexVoronoi.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace
{

template <typename EffectT>
void RunHexSmoke(const char* name, int frames = 60)
{
    auto hex = std::make_shared<GFXHex>(HEX_RINGS);
    std::vector<std::shared_ptr<GFXBase>> gfxVec{ hex };
    g_activeHexPtr = hex;
    g_activeHostGFX = hex.get();

    auto effect = std::make_unique<EffectT>();
    effect->Init(gfxVec);
    effect->Start();
    for (int f = 0; f < frames; ++f)
    {
        g_hostMillis += 33;
        effect->Draw();
    }
    effect.reset();

    if (hex->_oobCount != 0)
    {
        std::fprintf(stderr, "FAIL: %s had %d OOB access(es)\n", name, hex->_oobCount);
        std::exit(1);
    }
    std::printf("  %-24s OK (%d px, %d frames, %d writes)\n",
                name, hex->GetLEDCount(), frames, hex->_pixelsDrawn);
}

} // namespace

int main()
{
    std::printf("Running 19 real PatternHex*.h effects under ASan/UBSan (%d px)...\n",
                3 * HEX_RINGS * (HEX_RINGS - 1) + 1);
    RunHexSmoke<PatternHex3D>("PatternHex3D");
    RunHexSmoke<PatternHexAnt>("PatternHexAnt");
    RunHexSmoke<PatternHexBlackHole>("PatternHexBlackHole");
    RunHexSmoke<PatternHexBoids>("PatternHexBoids");
    RunHexSmoke<PatternHexClock>("PatternHexClock");
    RunHexSmoke<PatternHexFireworks>("PatternHexFireworks");
    RunHexSmoke<PatternHexGeometry>("PatternHexGeometry");
    RunHexSmoke<PatternHexKaleidoscope>("PatternHexKaleidoscope");
    RunHexSmoke<PatternHexLife>("PatternHexLife");
    RunHexSmoke<PatternHexLiquid>("PatternHexLiquid");
    RunHexSmoke<PatternHexMath>("PatternHexMath");
    RunHexSmoke<PatternHexMaze>("PatternHexMaze");
    RunHexSmoke<PatternHexPulse>("PatternHexPulse");
    RunHexSmoke<PatternHexRadar>("PatternHexRadar");
    RunHexSmoke<PatternHexRipple>("PatternHexRipple");
    RunHexSmoke<PatternHexSnowflake>("PatternHexSnowflake");
    RunHexSmoke<PatternHexSpiderweb>("PatternHexSpiderweb");
    RunHexSmoke<PatternHexTesla>("PatternHexTesla");
    RunHexSmoke<PatternHexVoronoi>("PatternHexVoronoi");
    std::printf("OK: all 19 real hex smoke checks passed\n");
    return 0;
}
