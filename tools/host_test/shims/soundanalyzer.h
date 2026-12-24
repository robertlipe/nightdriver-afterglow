//+--------------------------------------------------------------------------
//
// File:        soundanalyzer.h (host test shim)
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

#include <array>
#include <cstddef>
#include <cstdint>

struct HostAnalyzer
{
    static constexpr std::size_t kNumBands = 16;
    float _vuRatio = 1.5f;
    float _peakVU = 1.0f;
    float _minVU = 0.0f;
    std::array<float, kNumBands> _peaks{};

    float VURatio() const { return _vuRatio; }
    float VURatioFade() const { return _vuRatio; }
    float PeakVU() const { return _peakVU; }
    float MinVU() const { return _minVU; }
    float getPeak(std::size_t band) const { return band < kNumBands ? _peaks[band] : 0.0f; }
};

inline HostAnalyzer g_Analyzer;
