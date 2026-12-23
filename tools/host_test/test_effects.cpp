//+--------------------------------------------------------------------------
//
// File:        test_effects.cpp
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
//    Host-native ASan/UBSan test driver for real header-only NightDriver
//    effect math/simulation helpers (Boid.h, Vector.h, Geometry.h) without
//    requiring Arduino, ESP-IDF, FastLED, or ArduinoJson mocks.
//
//---------------------------------------------------------------------------

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

// Minimal Arduino math primitives used directly by Boid.h.
namespace
{
std::mt19937 g_rng(0xC0FFEEu);
}

inline long random(long minVal, long maxVal)
{
    if (maxVal <= minVal)
        return minVal;
    std::uniform_int_distribution<long> dist(minVal, maxVal - 1);
    return dist(g_rng);
}

inline float map(float x, float inMin, float inMax, float outMin, float outMax)
{
    return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

inline float radians(float deg)
{
    return deg * 0.017453292519943295f;
}

#ifndef MATRIX_WIDTH
#define MATRIX_WIDTH 64
#endif
#ifndef MATRIX_HEIGHT
#define MATRIX_HEIGHT 64
#endif

// Note: Boid.h/Geometry.h are real project headers included directly below.
#include "effects/matrix/Boid.h"
#include "effects/matrix/Geometry.h"

namespace
{

int g_failures = 0;

void Expect(bool cond, const char* name)
{
    if (!cond)
    {
        std::fprintf(stderr, "FAIL: %s\n", name);
        ++g_failures;
    }
}

void TestBoidSimulation(int width, int height, const char* label)
{
    constexpr uint8_t kBoidCount = 16;
    std::vector<Boid> boids;
    boids.reserve(kBoidCount);
    for (uint8_t i = 0; i < kBoidCount; ++i)
        boids.emplace_back(static_cast<float>(i % width), static_cast<float>(i % height));

    const PVector obstacle(width * 0.5f, height * 0.5f);
    for (int frame = 0; frame < 60; ++frame)
    {
        for (auto& b : boids)
        {
            b.run(boids.data(), kBoidCount);
            b.repelForce(obstacle, 8.0f);
            b.wrapAroundBorders();
            Expect(std::isfinite(b.location.x) && std::isfinite(b.location.y), label);
            Expect(std::isfinite(b.velocity.x) && std::isfinite(b.velocity.y), label);
        }
    }
}

void TestGeometryStructs()
{
    Vertex v(1.0f, 2.0f, 3.0f);
    Expect(v.x == 1.0f && v.y == 2.0f && v.z == 3.0f, "Vertex init");

    EdgePoint ep;
    ep.x = 10;
    ep.y = 20;
    ep.visible = true;
    Expect(ep.x == 10 && ep.y == 20 && ep.visible, "EdgePoint init");

    // Regression check for Vector2::operator!= (previously checked !(x == y)).
    const PVector a(1.0f, 1.0f);
    const PVector b(2.0f, 2.0f);
    Expect(a != b, "Vector2 operator!= with equal x,y");
    Expect(!(a != a), "Vector2 operator!= self");
}

} // namespace

int main()
{
    TestBoidSimulation(16, 16, "Boid 16x16");
    TestBoidSimulation(64, 64, "Boid 64x64");
    TestBoidSimulation(37, 23, "Boid 37x23");
    TestBoidSimulation(480, 320, "Boid 480x320");
    TestGeometryStructs();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "FAILED: %d check(s)\n", g_failures);
        return 1;
    }

    std::printf("OK: all host ASan/UBSan effect helper checks passed\n");
    return 0;
}
