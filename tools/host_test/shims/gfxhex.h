//+--------------------------------------------------------------------------
//
// File:        gfxhex.h (host test shim)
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
//---------------------------------------------------------------------------

#pragma once

#include "ledstripeffect.h"

#include <cmath>
#include <cstdlib>
#include <memory>
#include <optional>

#ifndef TOTAL_LEDS_IN_HEX
#define TOTAL_LEDS_IN_HEX (3 * HEX_RINGS * (HEX_RINGS - 1) + 1)
#endif

struct PixelCoord
{
    int x = 0;
    int y = 0;
    constexpr PixelCoord() = default;
    constexpr PixelCoord(int x_, int y_) : x(x_), y(y_) {}
};

struct HexCoord
{
    int q = 0;
    int r = 0;
    int s = 0;
    constexpr HexCoord() = default;
    constexpr HexCoord(int q_, int r_) : q(q_), r(r_), s(-q_ - r_) {}
    constexpr HexCoord(int q_, int r_, int s_) : q(q_), r(r_), s(s_) {}
    constexpr bool operator==(const HexCoord& o) const = default;
};

class GFXHex : public HostPatternGFX
{
public:
    int _rings = HEX_RINGS;

    explicit GFXHex(int rings = HEX_RINGS)
        : HostPatternGFX(3 * rings * (rings - 1) + 1, 1), _rings(rings)
    {
    }

    int GetLEDCount() const { return _width; }

    int AxialDistance(int q, int r) const
    {
        return (std::abs(q) + std::abs(q + r) + std::abs(r)) / 2;
    }

    int hexDistance(const HexCoord& a, const HexCoord& b) const
    {
        return (std::abs(a.q - b.q) + std::abs(a.r - b.r) + std::abs(a.s - b.s)) / 2;
    }

    HexCoord hexAdd(const HexCoord& a, const HexCoord& b) const
    {
        return HexCoord(a.q + b.q, a.r + b.r, a.s + b.s);
    }

    HexCoord getHexDirection(int dir) const
    {
        static constexpr HexCoord dirs[6] = {
            { 1, 0, -1 }, { 1, -1, 0 }, { 0, -1, 1 },
            { -1, 0, 1 }, { -1, 1, 0 }, { 0, 1, -1 }
        };
        return dirs[((dir % 6) + 6) % 6];
    }

    bool isValidHexCoord(const HexCoord& c) const
    {
        return hexDistance(c, HexCoord(0, 0, 0)) < _rings;
    }

    HexCoord indexToHexCoord(int idx) const
    {
        if (idx <= 0)
            return HexCoord(0, 0, 0);
        int cur = 1;
        for (int ring = 1; ring < _rings; ++ring)
        {
            for (const auto& c : getHexRing(ring))
            {
                if (cur == idx)
                    return c;
                ++cur;
            }
        }
        return HexCoord(0, 0, 0);
    }

    int hexCoordToIndex(const HexCoord& c) const
    {
        const int dist = hexDistance(c, HexCoord(0, 0, 0));
        if (dist >= _rings)
            return -1;
        return std::min(_width - 1, dist * 6 + std::abs(c.q + c.r) % 6);
    }

    void SetHexPixel(int q, int r, const CRGB& c)
    {
        const int dist = AxialDistance(q, r);
        if (dist >= _rings)
            return;
        const int idx = std::min(_width - 1, dist * 6 + std::abs(q + r) % 6);
        leds[idx] = c;
        ++_pixelsDrawn;
    }

    void setPixel(const HexCoord& c, const CRGB& color)
    {
        SetHexPixel(c.q, c.r, color);
    }

    void DrawRing(int ring, const CRGB& c)
    {
        if (ring < 0 || ring >= _rings)
            return;
        for (int q = -ring; q <= ring; ++q)
            for (int r = -ring; r <= ring; ++r)
                if (AxialDistance(q, r) == ring)
                    SetHexPixel(q, r, c);
    }

    std::vector<HexCoord> getHexRing(int ring) const
    {
        std::vector<HexCoord> coords;
        if (ring < 0 || ring >= _rings)
            return coords;
        for (int q = -ring; q <= ring; ++q)
            for (int r = -ring; r <= ring; ++r)
                if (AxialDistance(q, r) == ring)
                    coords.emplace_back(q, r);
        return coords;
    }

    std::vector<HexCoord> getHexSpiral(int maxRing = HEX_RINGS - 1) const
    {
        std::vector<HexCoord> coords;
        coords.emplace_back(0, 0);
        for (int ring = 1; ring <= maxRing && ring < _rings; ++ring)
            for (const auto& c : getHexRing(ring))
                coords.push_back(c);
        return coords;
    }

    PixelCoord hexToPixelFlatTop(const HexCoord& c, float size = 1.0f, const PixelCoord& origin = {}) const
    {
        const float x = origin.x + size * 1.5f * static_cast<float>(c.q);
        const float y = origin.y + size * 1.7320508f * (static_cast<float>(c.r) + static_cast<float>(c.q) * 0.5f);
        return PixelCoord(static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)));
    }

    HexCoord hexRotate(const HexCoord& c, int steps = 1) const
    {
        HexCoord r = c;
        const int s = ((steps % 6) + 6) % 6;
        for (int i = 0; i < s; ++i)
            r = HexCoord(-r.r, -r.s, -r.q);
        return r;
    }

    void fillHexagon(const HexCoord& center, int radius, const CRGB& color)
    {
        for (int ring = 0; ring <= radius && ring < _rings; ++ring)
            drawHexRing(center, ring, color);
    }

    void drawHexPixel(const HexCoord& c, const CRGB& color)
    {
        SetHexPixel(c.q, c.r, color);
    }

    std::optional<int> hexToIndex(const HexCoord& c) const
    {
        const int idx = hexCoordToIndex(c);
        return idx >= 0 ? std::optional<int>(idx) : std::nullopt;
    }

    HexCoord getHexNeighbor(const HexCoord& c, int dir) const
    {
        return hexAdd(c, getHexDirection(dir));
    }

    void drawHexLine(const HexCoord& a, const HexCoord& b, const CRGB& color)
    {
        const int n = hexDistance(a, b);
        if (n == 0)
        {
            drawHexPixel(a, color);
            return;
        }
        for (int i = 0; i <= n; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(n);
            const int q = static_cast<int>(std::lround(a.q + (b.q - a.q) * t));
            const int r = static_cast<int>(std::lround(a.r + (b.r - a.r) * t));
            drawHexPixel(HexCoord(q, r), color);
        }
    }

    void drawHexRing(const HexCoord& center, int ring, const CRGB& color)
    {
        if (ring < 0 || ring >= _rings)
            return;
        for (int q = -ring; q <= ring; ++q)
            for (int r = -ring; r <= ring; ++r)
                if (AxialDistance(q, r) == ring)
                    SetHexPixel(center.q + q, center.r + r, color);
    }
};

using HexagonGFX = GFXHex;

inline std::shared_ptr<HexagonGFX> g_activeHexPtr;
inline std::shared_ptr<HexagonGFX> hg() { return g_activeHexPtr; }
