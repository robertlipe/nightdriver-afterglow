//+--------------------------------------------------------------------------
//
// File:        Arduino.h (host test shim)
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
//    Minimal Arduino core shim for host C++26 ASan/UBSan effect testing.
//
//---------------------------------------------------------------------------

#pragma once

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <random>
#include <string>
#include <type_traits>

using byte = uint8_t;
using boolean = bool;
using uint = unsigned int;
using word = uint16_t;

inline unsigned long g_hostMillis = 1000;
inline unsigned long millis() { return g_hostMillis; }
inline unsigned long micros() { return g_hostMillis * 1000UL; }
inline void delay(unsigned long) {}

inline std::mt19937& HostRng()
{
    static std::mt19937 rng(0xC0FFEEu);
    return rng;
}

inline void randomSeed(unsigned long seed)
{
    HostRng().seed(static_cast<std::mt19937::result_type>(seed));
}

inline long random(long minVal, long maxVal)
{
    if (maxVal <= minVal)
        return minVal;
    std::uniform_int_distribution<long> dist(minVal, maxVal - 1);
    return dist(HostRng());
}

inline long random(long maxVal) { return random(0, maxVal); }

inline long map(long x, long inMin, long inMax, long outMin, long outMax)
{
    const long run = inMax - inMin;
    if (run == 0)
        return -1;
    const long rise = outMax - outMin;
    const long delta = x - inMin;
    return (delta * rise) / run + outMin;
}

inline float fmap(float x, float inMin, float inMax, float outMin, float outMax)
{
    if (inMax == inMin)
        return outMin;
    return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

template <typename T>
inline T constrain(T x, T lo, T hi)
{
    return std::max(lo, std::min(hi, x));
}

template <typename T>
constexpr T sq(T x)
{
    return x * x;
}

template <typename T, typename U>
constexpr auto min(T a, U b) { return (a < b) ? a : b; }

template <typename T, typename U>
constexpr auto max(T a, U b) { return (a > b) ? a : b; }

template <typename E>
constexpr auto to_value(E e) noexcept
{
    return static_cast<std::underlying_type_t<E>>(e);
}

inline float radians(float deg) { return deg * 0.017453292519943295f; }
inline float degrees(float rad) { return rad * 57.29577951308232f; }

class String : public std::string
{
public:
    using std::string::string;
    String() = default;
    String(const std::string& s) : std::string(s) {}
    String(std::string&& s) : std::string(std::move(s)) {}
    String(const char* s) : std::string(s ? s : "") {}
    explicit String(int v) : std::string(std::to_string(v)) {}
    explicit String(unsigned int v) : std::string(std::to_string(v)) {}
    explicit String(long v) : std::string(std::to_string(v)) {}
    explicit String(unsigned long v) : std::string(std::to_string(v)) {}
    explicit String(float v) : std::string(std::to_string(v)) {}

    bool isEmpty() const { return empty(); }
    long toInt() const { return std::strtol(c_str(), nullptr, 10); }
    float toFloat() const { return std::strtof(c_str(), nullptr); }
    bool equalsIgnoreCase(const String& o) const
    {
        if (size() != o.size())
            return false;
        for (size_t i = 0; i < size(); ++i)
            if (std::tolower(static_cast<unsigned char>((*this)[i])) !=
                std::tolower(static_cast<unsigned char>(o[i])))
                return false;
        return true;
    }
    String substring(size_t from) const { return from >= size() ? String() : String(substr(from)); }
    String substring(size_t from, size_t to) const
    {
        if (from >= size() || to <= from)
            return String();
        return String(substr(from, to - from));
    }
};

struct HostSerial
{
    template <typename T> void print(const T&) {}
    template <typename T> void println(const T&) {}
    void println() {}
};

inline HostSerial Serial;
