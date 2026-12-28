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
//    Host-native ASan/UBSan smoke driver for real header-only hex effects,
//    backed by the REAL HexagonGFX (include/gfxhex.h + src/gfxhex.cpp) and
//    REAL GFXBase (include/gfxbase.h + src/gfxbase.cpp).
//
//---------------------------------------------------------------------------

#define HEXAGON 1

#include "globals.h"
#include "ledstripeffect.h"
#include "gfxhex.h"

#include "effects/hex/PatternHex3D.h"
#include "effects/hex/PatternHexAnt.h"
#include "effects/hex/PatternHexBlackHole.h"
#include "effects/hex/PatternHexBoids.h"
#include "effects/hex/PatternHexClock.h"
#include "effects/hex/PatternHexFireworks.h"
#include "effects/hex/PatternHexFlowField.h"
#include "effects/hex/PatternHexGeometry.h"
#include "effects/hex/PatternHexKaleidoscope.h"
#include "effects/hex/PatternHexLife.h"
#include "effects/hex/PatternHexLiquid.h"
#include "effects/hex/PatternHexMath.h"
#include "effects/hex/PatternHexMaze.h"
#include "effects/hex/PatternHexPlasma.h"
#include "effects/hex/PatternHexPulse.h"
#include "effects/hex/PatternHexRadar.h"
#include "effects/hex/PatternHexRipple.h"
#include "effects/hex/PatternHexSnake.h"
#include "effects/hex/PatternHexSnowflake.h"
#include "effects/hex/PatternHexSpiderweb.h"
#include "effects/hex/PatternHexSpiral.h"
#include "effects/hex/PatternHexTerrain.h"
#include "effects/hex/PatternHexTesla.h"
#include "effects/hex/PatternHexVoronoi.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace
{

void TestRealHexGeometry()
{
    auto hex = std::make_shared<HexagonGFX>(TOTAL_LEDS_IN_HEX);
    // Center maps to a valid index and round-trips through INDEX_TO_HEX_COORD.
    auto centerIdx = hex->hexToIndex(HexCoord(0, 0));
    if (!centerIdx.has_value())
    {
        std::fprintf(stderr, "FAIL: hexToIndex(0,0) returned nullopt\n");
        std::exit(1);
    }
    HexCoord back = hex->indexToHexCoord(*centerIdx);
    if (back.q != 0 || back.r != 0 || back.s != 0)
    {
        std::fprintf(stderr, "FAIL: indexToHexCoord round-trip failed for (0,0)\n");
        std::exit(1);
    }
    // Every LED index 0..TOTAL_LEDS_IN_HEX-1 must round-trip cleanly.
    for (int i = 0; i < TOTAL_LEDS_IN_HEX; ++i)
    {
        HexCoord c = hex->indexToHexCoord(i);
        auto idx = hex->hexToIndex(c);
        if (!idx.has_value() || *idx != i)
        {
            std::fprintf(stderr, "FAIL: serpentine round-trip failed at idx %d -> (%d,%d,%d)\n",
                         i, c.q, c.r, c.s);
            std::exit(1);
        }
    }
    // Out-of-bounds hex must return nullopt.
    if (hex->hexToIndex(HexCoord(HEX_RINGS, 0)).has_value())
    {
        std::fprintf(stderr, "FAIL: out-of-bounds hexToIndex returned a value\n");
        std::exit(1);
    }

    // Cartesian API invariant: every (x, y) accepted by isValidPixel() must
    // map into [0, _ledcount) and be safe to read/write via setPixel/getPixel/drawPixel.
    int validCartesian = 0;
    for (int y = -2; y <= 32; ++y)
    {
        for (int x = -2; x <= 32; ++x)
        {
            if (hex->isValidPixel(static_cast<uint>(x), static_cast<uint>(y)))
            {
                const int mapped = static_cast<int>(hex->XY(x, y));
                if (mapped < 0 || mapped >= TOTAL_LEDS_IN_HEX)
                {
                    std::fprintf(stderr, "FAIL: isValidPixel(%d,%d) true but XY=%d\n", x, y, mapped);
                    std::exit(1);
                }
                hex->setPixel(x, y, CRGB(CRGB::Red));
                hex->drawPixel(x, y, CRGB(CRGB::Blue));
                (void)hex->getPixel(x, y);
                ++validCartesian;
            }
        }
    }
    if (validCartesian == 0)
    {
        std::fprintf(stderr, "FAIL: no Cartesian coordinates accepted by HexagonGFX::isValidPixel\n");
        std::exit(1);
    }
    std::printf("  %-24s OK (%d serpentine indices round-tripped, %d cartesian checks)\n",
                "HexagonGFX geometry", TOTAL_LEDS_IN_HEX, validCartesian);
}

template <typename EffectT>
void RunHexSmoke(const char* name, int frames = 60)
{
    auto hex = std::make_shared<HexagonGFX>(TOTAL_LEDS_IN_HEX);
    std::vector<std::shared_ptr<GFXBase>> gfxVec{ hex };
    g_ptrSystem->GetEffectManager()._activeGfx = hex.get();

    auto effect = std::make_unique<EffectT>();
    effect->Init(gfxVec);
    effect->Start();
    for (int f = 0; f < frames; ++f)
    {
        g_hostMillis += 33;
        effect->Draw();
    }
    effect.reset();

    size_t lit = 0;
    for (size_t i = 0; i < TOTAL_LEDS_IN_HEX; ++i)
        if (hex->leds[i])
            ++lit;

    std::printf("  %-24s OK (%d px, %d frames, %zu lit)\n",
                name, TOTAL_LEDS_IN_HEX, frames, lit);
}

} // namespace

int main()
{
    std::printf("Running REAL HexagonGFX geometry + 24 PatternHex*.h effects under ASan/UBSan (%d px)...\n",
                TOTAL_LEDS_IN_HEX);
    TestRealHexGeometry();
    RunHexSmoke<PatternHex3D>("PatternHex3D");
    RunHexSmoke<PatternHexAnt>("PatternHexAnt");
    RunHexSmoke<PatternHexBlackHole>("PatternHexBlackHole");
    RunHexSmoke<PatternHexBoids>("PatternHexBoids");
    RunHexSmoke<PatternHexClock>("PatternHexClock");
    RunHexSmoke<PatternHexFireworks>("PatternHexFireworks");
    RunHexSmoke<PatternHexFlowField>("PatternHexFlowField");
    RunHexSmoke<PatternHexGeometry>("PatternHexGeometry");
    RunHexSmoke<PatternHexKaleidoscope>("PatternHexKaleidoscope");
    RunHexSmoke<PatternHexLife>("PatternHexLife");
    RunHexSmoke<PatternHexLiquid>("PatternHexLiquid");
    RunHexSmoke<PatternHexMath>("PatternHexMath");
    RunHexSmoke<PatternHexMaze>("PatternHexMaze");
    RunHexSmoke<PatternHexPlasma>("PatternHexPlasma");
    RunHexSmoke<PatternHexPulse>("PatternHexPulse");
    RunHexSmoke<PatternHexRadar>("PatternHexRadar");
    RunHexSmoke<PatternHexRipple>("PatternHexRipple");
    RunHexSmoke<PatternHexSnake>("PatternHexSnake");
    RunHexSmoke<PatternHexSnowflake>("PatternHexSnowflake");
    RunHexSmoke<PatternHexSpiderweb>("PatternHexSpiderweb");
    RunHexSmoke<PatternHexSpiral>("PatternHexSpiral");
    RunHexSmoke<PatternHexTerrain>("PatternHexTerrain");
    RunHexSmoke<PatternHexTesla>("PatternHexTesla");
    RunHexSmoke<PatternHexVoronoi>("PatternHexVoronoi");
    std::printf("OK: REAL HexagonGFX + all 24 hex smoke checks passed\n");
    return 0;
}
