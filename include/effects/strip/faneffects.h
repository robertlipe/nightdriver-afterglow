#pragma once
//+--------------------------------------------------------------------------
//
// File:        faneffects.h
//
// NightDriverStrip - (c) 2018 Plummer's Software LLC.  All Rights Reserved.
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
//    Fan effects generally have attributes specific to being arranged as
//    circles, and this code also provides a way to draw into those circles
//    in a bottom up, top down, or sideways direction as well.
//
// History:     Apr-13-2019         Davepl      Adapted from LEDWifiSocket
//
//---------------------------------------------------------------------------


#include <array>
#include <cmath>

#include "effects.h"
#include "ledstripeffect.h"
#include "paletteeffect.h"
#include "soundanalyzer.h"
#include "random_utils.h"

// Simple definitions of what direction we're talking about

enum PixelOrder
{
  Sequential = 0,
  Reverse = 1,
  BottomUp = 2,
  TopDown = 4,
  LeftRight = 8,
  RightLeft = 16
};

inline void RotateForward(int iStart, int length = FAN_SIZE, int count = 1)
{
  if (iStart < 0 || iStart + length > (int)FastLED.size())
    return;
  std::rotate(&FastLED.leds()[iStart], &FastLED.leds()[iStart + count], &FastLED.leds()[iStart + length]);
}

inline void RotateReverse(int iStart, int length = FAN_SIZE, int count = 1)
{
  if (iStart < 0 || iStart + length > (int)FastLED.size())
    return;
  std::rotate(&FastLED.leds()[iStart], &FastLED.leds()[iStart + length - count], &FastLED.leds()[iStart + length]);
}

// Rotate
//
// Rotate all the pixels in the buffer forward or back

inline void RotateAll(bool bForward = true, int count = 1)
{
  if (bForward)
    RotateForward(0, count);
  else
    RotateReverse(0, count);
}

// RotateFan
//
// Rotate one circular section within itself, like a single fan

inline void RotateFan(int iFan, bool bForward = true, int count = 1)
{
  int iStart = iFan * FAN_SIZE;
  if (iStart < 0 || iStart + FAN_SIZE > (int)FastLED.size())
    return;
  if (bForward)
    RotateForward(iStart, FAN_SIZE, count);
  else
    RotateReverse(iStart, FAN_SIZE, count);
}

// Get the pixel position working our way over a circle, rather than around it.
// For a 24 led ring this return 0, 23, 1, 22, 2, 21, 3, 20, 4, 19, etc...

inline int16_t GetRingPixelPosition(float fPos, int16_t ringSize)
{
  if (fPos < 0)
  {
    debugW("GetRingPixelPosition called with negative value %f", fPos);
    return 0;
  }

  int pos = fPos;
  if (pos & 1)
    return ringSize - 1 - pos / 2;
  else
    return pos / 2;
}

// GetFanPixelOrder
//
// Returns the sequential strip postion of a an LED on the fans based
// on the index and direction specified, like 32nd most TopDown pixel.

inline int GetFanPixelOrder(int iPos, PixelOrder order = Sequential)
{
  if (iPos < 0)
    debugW("Calling GetFanPixelOrder with negative index: %d", iPos);

  while (iPos < 0)
    iPos += FAN_SIZE;

  if (iPos >= NUM_FANS * FAN_SIZE)
  {
    if (order == TopDown)
      return (int)FastLED.size() - 1 - (iPos - NUM_FANS * FAN_SIZE);
    else
      return iPos;
  }

  int fanPos = iPos % FAN_SIZE;
  int fanBase = iPos - fanPos;

  switch (order)
  {
  case BottomUp:
    return fanBase + ((GetRingPixelPosition(fanPos, RING_SIZE_0) + LED_FAN_OFFSET_BU) % FAN_SIZE);

  case TopDown:
    return fanBase + ((GetRingPixelPosition(fanPos, RING_SIZE_0) + LED_FAN_OFFSET_TD) % FAN_SIZE);

  case LeftRight:
    return fanBase + ((GetRingPixelPosition(fanPos, RING_SIZE_0) + LED_FAN_OFFSET_LR) % FAN_SIZE);

  case RightLeft:
    return fanBase + ((GetRingPixelPosition(fanPos, RING_SIZE_0) + LED_FAN_OFFSET_RL) % FAN_SIZE);

  case Reverse:
    return (int)FastLED.size() - 1 - fanPos;

  case Sequential:
  default:
    return fanBase + fanPos;
  }
}

// ClearFanPixels
//
// Clears pixels logically into a fan bank in a direction such as top down rather than
// just straight sequential strip order

inline void ClearFanPixels(float fPos, float count, PixelOrder order = Sequential, int iFan = 0)
{
  fPos += iFan * FAN_SIZE;
  while (count > 0)
  {
    auto index = GetFanPixelOrder(fPos + (int)count, order);
    for (int i = 0; i < FastLED.count(); i++)
    {
      if (index >= 0 && index < (int)FastLED[i].size())
        FastLED[i][index] = CRGB::Black;
    }
    count--;
  }
}

// GetRingSize
//
// Returns the size of the Nth ring

inline int GetRingSize(int iRing)
{
  return g_aRingSizeTable[iRing];
}

// GetFanIndex
//
// Given the index into NUM_LEDS, returns the index of the fan that this must belong to

inline int GetFanIndex(float fPos)
{
  return fPos / FAN_SIZE;
}

// GetRingIndex
//
// Ggiven the index into NUM_LEDS or FAN_SIZE, returns the index of the ring this must be on

inline int GetRingIndex(float fPos)
{
  fPos = fmod(fPos, FAN_SIZE);
  int iRing = 0;
  do
  {
    if (fPos < GetRingSize(iRing))
    {
      return iRing;
    }
    else
    {
      fPos -= GetRingSize(iRing);
      iRing++;
    }
  } while (iRing < NUM_RINGS);
  return iRing;
}

// GetRingPos
//
// Given the index into NUM_LEDS or FAN_SIZE, returns the index of the LED on the current ring

inline int GetRingPos(float fPos)
{
  fPos = fmod(fPos, FAN_SIZE);
  for (int iRing = 0; iRing < NUM_RINGS; iRing++)
  {
    if (fPos < GetRingSize(iRing))
      return fPos;
    fPos -= GetRingSize(iRing);
  }
  return 0;
}

// DrawFanPixels
//
// A fan is a ring set with a single ring

inline void DrawFanPixels(float fPos, float count, CRGB color, PixelOrder order = Sequential, int iFan = 0)
{
  fPos += iFan * FAN_SIZE;

  if (fPos < 0.0f || count < 0.0f)
  {
    debugE("DrawFanPixels called with invalid fPos=%f, count=%f", fPos, count);
    return;
  }

  // On setups where physical LEDs < virtual LEDs, cleanly ignore pixels past the physical strip.
  if (fPos >= (float)FastLED.size())
    return;

  // Clamp count so we don't attempt to draw past the physical strip.
  if (fPos + count > (float)FastLED.size())
  {
    count = (float)FastLED.size() - fPos;
  }

  // Calculate how much the first pixel will hold

  float availFirstPixel = 1.0f - (fPos - (long)(fPos));
  float amtFirstPixel = min(availFirstPixel, count);
  float remaining = count;
  int iPos = fPos;

  // Blend (add) in the color of the first partial pixel

  if (remaining > 0.0f && amtFirstPixel > 0.0f && iPos < (int)FastLED.size())
  {
    auto index = GetFanPixelOrder(iPos, order);
    CRGB newColor = LEDStripEffect::ColorFraction(color, amtFirstPixel);
    for (int i = 0; i < FastLED.count(); i++)
    {
      if (index >= 0 && index < (int)FastLED[i].size())
      {
        auto l = FastLED[i][index];
        l += newColor;
        FastLED[i][index] = l;
      }
    }
    iPos++;
    remaining -= amtFirstPixel;
  }

  // Now draw any full pixels in the middle

  while (remaining > 1.0f && iPos < (int)FastLED.size())
  {
    auto index = GetFanPixelOrder(iPos, order);
    for (int i = 0; i < FastLED.count(); i++)
    {
      if (index >= 0 && index < (int)FastLED[i].size())
        FastLED[i][index] += color;
    }
    iPos++;
    remaining--;
  }

  // Draw tail pixel, up to a single full pixel

  if (remaining > 0.0f)
  {
    auto index = GetFanPixelOrder(iPos, order);
    CRGB tailColor = LEDStripEffect::ColorFraction(color, remaining);
    for (int i = 0; i < FastLED.count(); i++)
    {
      if (index >= 0 && index < (int)FastLED[i].size())
        FastLED[i][index] += tailColor;
    }
  }
}

// DrawRingPixels
//
// With multiple rings, a fan or insulator becomes a ringset, and this function will
// draw to particular ring within a particular insulator.  If merge is true the color
// is added to the cell, if false it is replaced.

inline void DrawRingPixels(float fPos, float count, CRGB color, int iInsulator, int iRing, bool bMerge = true)
{
  if (iRing < 0 || iRing >= MAX_RINGS)
  {
    debugE("DrawRingPixels called with invalid iRing=%d (MAX_RINGS=%d)", iRing, MAX_RINGS);
    return;
  }

  // bPos will be the start of this ring (relative to NUM_LEDS)
  int bPos = 0;
  for (int i = 0; i < iRing; i++)
    bPos += g_aRingSizeTable[i];
  bPos += iInsulator * FAN_SIZE;

  if (fPos < 0.0f || count < 0.0f)
  {
    debugE("DrawRingPixels called with invalid fPos=%f, count=%f", fPos, count);
    return;
  }

  // On setups where physical LEDs < virtual LEDs (or insulator offset walks off strip),
  // cleanly ignore drawing outside physical controller buffer rather than logging an error.
  if (bPos + fPos >= (float)FastLED.size())
    return;

  // Clamp count so we don't attempt to draw past the physical strip
  if (bPos + fPos + count > (float)FastLED.size())
  {
    count = (float)FastLED.size() - (bPos + fPos);
  }

  // Calculate how much the first pixel will hold

  float availFirstPixel = 1.0f - (fPos - (long)(fPos));
  float amtFirstPixel = min(availFirstPixel, count);
  float remaining = count;
  int iPos = fPos;
  // Blend (add) in the color of the first partial pixel

  iPos %= GetRingSize(iRing);
  if (remaining > 0.0f && amtFirstPixel > 0.0f)
  {
    int idx = bPos + iPos;
    CRGB newColor = LEDStripEffect::ColorFraction(color, amtFirstPixel);
    for (int i = 0; i < FastLED.count(); i++)
    {
      if (idx >= 0 && idx < (int)FastLED[i].size())
      {
        if (!bMerge)
          FastLED[i][idx] = CRGB::Black;
        FastLED[i][idx] += newColor;
      }
    }
    iPos++;
    remaining -= amtFirstPixel;
  }

  // Now draw any full pixels in the middle

  while (remaining > 1.0f)
  {
    iPos %= GetRingSize(iRing);
    int idx = bPos + iPos;
    for (int i = 0; i < FastLED.count(); i++)
    {
      if (idx >= 0 && idx < (int)FastLED[i].size())
      {
        if (!bMerge)
          FastLED[i][idx] = CRGB::Black;
        FastLED[i][idx] += color;
      }
    }
    iPos++;
    remaining--;
  }

  // Draw tail pixel, up to a single full pixel

  iPos %= GetRingSize(iRing);
  if (remaining > 0.0f)
  {
    int idx = bPos + iPos;
    CRGB tailColor = LEDStripEffect::ColorFraction(color, remaining);
    for (int i = 0; i < FastLED.count(); i++)
    {
      if (idx >= 0 && idx < (int)FastLED[i].size())
      {
        if (!bMerge)
          FastLED[i][idx] = CRGB::Black;
        FastLED[i][idx] += tailColor;
      }
    }
  }
}

inline void FillRingPixels(CRGB color, int iInsulator, int iRing)
{
  DrawRingPixels(0, g_aRingSizeTable[iRing], color, iInsulator, iRing);
}

class EmptyEffect : public EffectWithId<EmptyEffect>
{
  using EffectWithId<EmptyEffect>::EffectWithId;

  void Draw() override
  {
    FastLED.clear(false);
    DrawEffect();
    delay(20);
  }

  void DrawEffect()
  {
  }
};

class FanBeatEffect : public EffectWithId<FanBeatEffect>
{
  public:

  FanBeatEffect(const String & strName) : EffectWithId<FanBeatEffect>(strName) {}

  explicit FanBeatEffect(const JsonObjectConst& jsonObject) : EffectWithId<FanBeatEffect>(jsonObject) {}

  void Draw() override
  {
    fadeAllChannelsToBlackBy(20);
    DrawEffect();
    delay(20);
  }

  void OnBeat()
  {
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
    if (numFans <= 0)
      return;
    int passes = (int)g_Analyzer.VURatio();
    for (int iPass = 0; iPass < passes; iPass++)
    {
      int iFan = random(0, numFans);
      int innerPasses = random(1, (int)g_Analyzer.VURatio());
      CRGB c = CHSV(random(0, 255), 255, 255);

      for (int iInnerPass = 0; iInnerPass < innerPasses; iInnerPass++)
      {
        if (iFan < numFans)
          DrawFanPixels(0, FAN_SIZE, c, Sequential, iFan++);
      }
    }

    CRGB c = CHSV(random(0, 255), 255, 255);
    for (size_t i = numFans * FAN_SIZE; i < _cLEDs; i++)
      g()->setPixel(i, c);
  }

  void DrawEffect()
  {
    static bool latch = false;
    static float minVUSeen = 0.0;

    if (latch)
    {
      if (g_Analyzer.VURatio() < minVUSeen)
        minVUSeen = g_Analyzer.VURatio();
    }

    if (g_Analyzer.VURatio() < 0.25f) // Crossing center going up
    {
      latch = true;
      minVUSeen = g_Analyzer.VURatio();
    }

    if (latch)
    {
      if (g_Analyzer.VURatio() > 1.5f)
      {
        if (random_range(1.0f, 3.0f) < g_Analyzer.VURatio())
        {
          latch = false;
          OnBeat();
        }
      }
    }
  }
};

class CountEffect : public EffectWithId<CountEffect>
{
    using EffectWithId<CountEffect>::EffectWithId;

private:

  const int DRAW_LEN = 16;
  const int OPEN_LEN = NUM_FANS * FAN_SIZE - DRAW_LEN;

public:

  void Draw() override
  {
    int openLen = static_cast<int>(_cLEDs) - DRAW_LEN;
    if (openLen <= 0)
      return;
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
    static float i = 0;
    EVERY_N_MILLISECONDS(30)
    {
      i += 0.5f;

      if (i >= openLen)
        i -= openLen;

      FastLED.clear();
      float t = i;
      for (int z = 0; z < numFans; z += 3)
      {
        CRGB c = CHSV(z * 48, 255, 255);
        DrawFanPixels(t, DRAW_LEN, c, BottomUp);
        t += FAN_SIZE * 3;
        if (t >= openLen)
          t -= openLen;
      }

      FastLED.show();
    }
  }
};

class TapeReelEffect : public EffectWithId<TapeReelEffect>
{
private:

  std::array<float, NUM_FANS> ReelPos = {0};
  std::array<float, NUM_FANS> ReelDir = {0};

public:

  TapeReelEffect(const String & strName) : EffectWithId<TapeReelEffect>(strName) {}
  explicit TapeReelEffect(const JsonObjectConst& jsonObject) : EffectWithId<TapeReelEffect>(jsonObject) {}

  void Draw() override
  {
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));

    EVERY_N_MILLISECONDS(250)
    {
      for (int i = 0; i < numFans; i++)
      {
        if (random(0, 100) < 40) // 40% Chance of attempting to do something
        {
          int action = random(0, 3); // Generate a random outcome
          if (action == 0)
          {
            ReelDir[i] = 0; // 0 -> Stop the Reel
          }
          else if (action == 1)
          {
            if (ReelDir[i] == 0)
            {
              ReelDir[i] = -1; // 1 -> Spin Backwards, or accel if already doing so
            }
            else
            {
              ReelDir[i] -= .5f;
            }
          }
          else if (action == 2)
          {
            if (ReelDir[i] == 0) // 2 -> Spin Forwards, or accel if already doing so
            {
              ReelDir[i] = 1;
            }
            else
            {
              ReelDir[i] += .5f;
            }
          }
        }
      }
    }

    EVERY_N_MILLISECONDS(20) // Update the reels based on the direction
    {
      for (int i = 0; i < numFans; i++)
      {
        ReelPos[i] = fmod(ReelPos[i] + ReelDir[i], (float)FAN_SIZE);
        if (ReelPos[i] < 0.0f)
          ReelPos[i] += FAN_SIZE;
      }
    }

    EVERY_N_MILLISECONDS(20) // Draw the Effect
    {
      FastLED.clear(false);
      DrawEffect();
    }
  }

  void DrawEffect()
  {
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
    int fanBase = 0;
    for (int i = 0; i < numFans; i++, fanBase += FAN_SIZE)
    {
      float pos = ReelPos[i];
      auto drawWrapped = [fanBase](float relPos, CRGB color)
      {
        float p = fmod(relPos, (float)FAN_SIZE);
        if (p < 0.0f)
          p += FAN_SIZE;
        if (fanBase + (int)p < (int)FastLED.size())
        {
          if (fanBase + p + 1.0f <= FastLED.size())
            DrawFanPixels(fanBase + p, 1.0f, color);
          else
          {
            float avail = FastLED.size() - (fanBase + p);
            DrawFanPixels(fanBase + p, avail, color);
            DrawFanPixels(fanBase, 1.0f - avail, color);
          }
        }
      };
      drawWrapped(pos, CRGB::White);
      drawWrapped(pos + 1.0f, CRGB::Blue);
      drawWrapped(pos + FAN_SIZE / 2.0f, CRGB::White);
      drawWrapped(pos + FAN_SIZE / 2.0f + 1.0f, CRGB::Blue);
    }
  }
};

class PaletteReelEffect : public EffectWithId<PaletteReelEffect>
{
private:
  std::array<float, NUM_FANS> ReelPos = {0};
  std::array<float, NUM_FANS> ReelDir = {0};
  std::array<int, NUM_FANS> ColorOffset = {0};

public:
  PaletteReelEffect(const String & strName) : EffectWithId<PaletteReelEffect>(strName) {}

  explicit PaletteReelEffect(const JsonObjectConst& jsonObject) : EffectWithId<PaletteReelEffect>(jsonObject) {}

  void Draw() override
  {
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));

    EVERY_N_MILLISECONDS(250)
    {
      for (int i = 0; i < numFans; i++)
      {
        if (random(0, 100) < 50 * g_Analyzer.VURatio()) // 40% Chance of attempting to do something
        {
          int action = random(0, 3); // Generate a random outcome
          if (action == 0 || action == 3)
          {
            ReelDir[i] = 0; // 0 -> Stop the Reel
          }
          else if (action == 1)
          {
            if (g_Analyzer.VURatio() > 0.5f)
            {
              if (ReelDir[i] == 0)
              {
                ColorOffset[i] = random(0, 255);
                ReelDir[i] = -1; // 1 -> Spin Backwards, or accel if already doing so
              }
              else
              {
                ReelDir[i] -= .5f;
              }
            }
          }
          else if (action == 2)
          {
            if (g_Analyzer.VURatio() > 0.5f)
            {
              if (ReelDir[i] == 0) // 2 -> Spin Forwards, or accel if already doing so
              {
                ColorOffset[i] = random(0, 255);
                ReelDir[i] = 1;
              }
              else
              {
                ReelDir[i] += .5f;
              }
            }
          }
        }
      }
    }

    EVERY_N_MILLISECONDS(20) // Update the reels based on the direction
    {
      for (int i = 0; i < numFans; i++)
      {
        ReelPos[i] = fmod(ReelPos[i] + ReelDir[i] * (2 + g_Analyzer.VURatio()), (float)FAN_SIZE);
        if (ReelPos[i] < 0.0f)
          ReelPos[i] += FAN_SIZE;
      }
    }

    EVERY_N_MILLISECONDS(20) // Draw the Effect
    {
      fadeAllChannelsToBlackBy(20);
      DrawEffect();
    }
  }

  void DrawEffect()
  {
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
    int fanBase = 0;
    for (int i = 0; i < numFans; i++, fanBase += FAN_SIZE)
    {
      if (fanBase >= (int)FastLED.size())
        break;
      if (ReelDir[i] != 0)
      {
        int pos = ReelPos[i];
        ClearFanPixels(0, 16, Sequential, i);
        for (int x = 0; x < FAN_SIZE; x++)
        {
          int pixelIdx = fanBase + ((pos + x) % FAN_SIZE);
          if (pixelIdx < (int)FastLED.size())
          {
            DrawFanPixels(pixelIdx, 1, ColorFromPalette(RainbowColors_p, ColorOffset[i] + x * 4, 255, NOBLEND));
          }
        }
      }
    }
  }
};

class PaletteSpinEffect : public EffectWithId<PaletteSpinEffect>
{
private:
    const CRGBPalette16 _Palette;
    bool _bReplaceMagenta;
    float _sparkleChance;
    std::array<float, NUM_FANS> ReelPos = {0};
    std::array<int, NUM_FANS> ColorOffset = {0};

public:
  PaletteSpinEffect(const String &strName, const CRGBPalette16 &palette, bool bReplace, float sparkleChance = 0.0)
  : EffectWithId<PaletteSpinEffect>(strName),
        _Palette(palette),
        _bReplaceMagenta(bReplace),
        _sparkleChance(sparkleChance)
  {
  }

  explicit PaletteSpinEffect(const JsonObjectConst& jsonObject)
      : EffectWithId<PaletteSpinEffect>(jsonObject),
        _Palette(jsonObject[PTY_PALETTE].as<CRGBPalette16>()),
        _bReplaceMagenta(jsonObject["rpm"]),
        _sparkleChance(jsonObject["sch"])
  {
  }

  bool SerializeToJSON(JsonObject& jsonObject) override
  {
    auto jsonDoc = CreateJsonDocument();

    JsonObject root = jsonDoc.to<JsonObject>();
    LEDStripEffect::SerializeToJSON(root);

    jsonDoc[PTY_PALETTE] = _Palette;
    jsonDoc["rpm"] = _bReplaceMagenta;
    jsonDoc["sch"] = _sparkleChance;

    return SetIfNotOverflowed(jsonDoc, jsonObject, __PRETTY_FUNCTION__);
  }

  void Draw() override
  {
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));

    EVERY_N_MILLISECONDS(20) // Update the reels based on the direction
    {
      for (int i = 0; i < numFans; i++)
      {
        ReelPos[i] = fmod(ReelPos[i] + 0.25f, (float)FAN_SIZE);
        if (ReelPos[i] < 0.0f)
          ReelPos[i] += FAN_SIZE;
      }
    }

    EVERY_N_MILLISECONDS(20) // Draw the Effect
    {
      fadeAllChannelsToBlackBy(20);
      DrawEffect();
    }
  }

  void DrawEffect()
  {
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
    for (int i = 0; i < numFans; i++)
    {
      const int fanBase = i * FAN_SIZE;
      if (fanBase >= (int)FastLED.size())
        break;
      ClearFanPixels(0, FAN_SIZE, Sequential, i);
      const int maxDraw = min<int>(FAN_SIZE, (int)FastLED.size() - fanBase);
      for (int x = 0; x < maxDraw; x++)
      {
        float q = fmod(ReelPos[i] + x, FAN_SIZE);
        CRGB c = ColorFromPalette(_Palette, 255.0f * q / FAN_SIZE, 255, NOBLEND);
        if (_bReplaceMagenta && c == CRGB(CRGB::Magenta))
          c = CRGB(CHSV(beatsin8(2, 0, 255), 255, 255));
        if (random_range(0.0f, 10.f) < _sparkleChance)
          c = CRGB::White;
        DrawFanPixels(x, 1, c, Sequential, i);
      }
    }
  }
};
class ColorCycleEffect : public EffectWithId<ColorCycleEffect>
{
private:
  PixelOrder _order;
  int _step;

public:
  ColorCycleEffect(PixelOrder order = Sequential, int step = 8)
  : EffectWithId<ColorCycleEffect>("ColorCylceEffect"),
      _order(order),
      _step(step)
  {
  }

  explicit ColorCycleEffect(const JsonObjectConst& jsonObject)
    : EffectWithId<ColorCycleEffect>(jsonObject),
      _order((PixelOrder)jsonObject[PTY_ORDER]),
      _step(jsonObject["stp"])
  {
  }

  bool SerializeToJSON(JsonObject& jsonObject) override
  {
    auto jsonDoc = CreateJsonDocument();

    JsonObject root = jsonDoc.to<JsonObject>();
    LEDStripEffect::SerializeToJSON(root);

    jsonDoc[PTY_ORDER] = to_value(_order);
    jsonDoc["stp"] = _step;

    return SetIfNotOverflowed(jsonDoc, jsonObject, __PRETTY_FUNCTION__);
  }

  void Draw() override
  {
    FastLED.clear(false);
    DrawEffect();
  }

  void DrawEffect()
  {
    static uint8_t basehue = 0;
    EVERY_N_MILLISECONDS(20)
    {
      basehue += 1;
    }
    const size_t drawCount = min(this->_cLEDs, FastLED.size());
    uint8_t hue = basehue;
    for (size_t i = 0; i < drawCount; i++, hue += _step)
      DrawFanPixels(i, 1, CHSV(hue, 255, 255), _order);
  }
};

class ColorCycleEffectBottomUp : public EffectWithId<ColorCycleEffectBottomUp>
{
public:
  using EffectWithId<ColorCycleEffectBottomUp>::EffectWithId;

  void Draw() override
  {
    FastLED.clear(false);
    DrawEffect();
  }

  void DrawEffect()
  {
    static uint8_t basehue = 0;
    EVERY_N_MILLISECONDS(20)
    {
      basehue += 2;
    }
    const size_t drawCount = min(this->_cLEDs, FastLED.size());
    uint8_t hue = basehue;
    for (size_t i = 0; i < drawCount; i++, hue += 8)
      DrawFanPixels(i, 1, CHSV(hue, 255, 255), BottomUp);
  }
};

class ColorCycleEffectTopDown : public EffectWithId<ColorCycleEffectTopDown>
{
public:
  using EffectWithId<ColorCycleEffectTopDown>::EffectWithId;

  void Draw() override
  {
    FastLED.clear(false);
    DrawEffect();
  }

  void DrawEffect()
  {
    static uint8_t basehue = 0;
    EVERY_N_MILLISECONDS(30)
    {
      basehue += 1;
    }
    const size_t drawCount = min(this->_cLEDs, FastLED.size());
    uint8_t hue = basehue;
    for (size_t i = 0; i < drawCount; i++, hue += 4)
      DrawFanPixels(i, 1, CHSV(hue, 255, 255), TopDown);
  }
};

class ColorCycleEffectSequential : public EffectWithId<ColorCycleEffectSequential>
{
public:
  using EffectWithId<ColorCycleEffectSequential>::EffectWithId;

  void Draw() override
  {
    FastLED.clear(false);
    DrawEffect();
  }

  void DrawEffect()
  {
    static uint8_t basehue = 0;
    EVERY_N_MILLISECONDS(30)
    {
      basehue += 1;
    }
    const size_t drawCount = min(this->_cLEDs, FastLED.size());
    uint8_t hue = basehue;
    for (size_t i = 0; i < drawCount; i++, hue += 4)
      DrawFanPixels(i, 1, CHSV(hue, 255, 255), Sequential);
  }
};

class SpinningPaletteEffect : public PaletteEffectBase<SpinningPaletteEffect>
{
private:

  int iRotate = 0;

public:

  using PaletteEffectBase<SpinningPaletteEffect>::PaletteEffectBase;

  void Draw() override
  {
    PaletteEffectBase<SpinningPaletteEffect>::Draw();
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
    for (int i = 0; i < numFans; i++)
    {
      RotateFan(i, (i / 2) * 2 == i ? true : false, iRotate);
    }

    EVERY_N_MILLISECONDS(25)
    {
      iRotate = (iRotate + 1) % FAN_SIZE;
    }
  }
};

class ColorCycleEffectRightLeft : public EffectWithId<ColorCycleEffectRightLeft>
{
public:

  using EffectWithId<ColorCycleEffectRightLeft>::EffectWithId;

  void Draw() override
  {
    FastLED.clear(false);
    DrawEffect();
    delay(20);
  }

  void DrawEffect()
  {
    static uint8_t basehue = 0;
    basehue += 8;
    const size_t drawCount = min(this->_cLEDs, FastLED.size());
    uint8_t hue = basehue;
    for (size_t i = 0; i < drawCount; i++, hue += 16)
      DrawFanPixels(i, 1, CHSV(hue, 255, 255), RightLeft);
  }
};

class ColorCycleEffectLeftRight : public EffectWithId<ColorCycleEffectLeftRight>
{
public:

  using EffectWithId<ColorCycleEffectLeftRight>::EffectWithId;

  void Draw() override
  {
    FastLED.clear(false);
    DrawEffect();
    delay(20);
  }

  void DrawEffect()
  {
    static uint8_t basehue = 0;
    basehue += 8;
    const size_t drawCount = min(this->_cLEDs, FastLED.size());
    uint8_t hue = basehue;
    for (size_t i = 0; i < drawCount; i++, hue += 16)
      DrawFanPixels(i, 1, CHSV(hue, 255, 255), LeftRight);
  }
};

template<typename TEffect>
class FireFanEffectBase : public EffectWithId<TEffect>
{
protected:
  CRGBPalette16 Palette;
  int LEDCount; // Number of LEDs total
  int CellsPerLED;
  float Cooling;     // Rate at which the pixels cool off
  int Sparks;      // How many sparks will be attempted each frame
  int SparkHeight; // If created, max height for a spark
  uint8_t Sparking;    // Probability of a spark each attempt
  bool bReversed;  // If reversed we draw from 0 outwards
  bool bMirrored;  // If mirrored we split and duplicate the drawing
  bool bMulticolor; // If true each channel spoke will be a different color
  uint8_t MaxSparkTemp; // How hot a spark can be

  PixelOrder Order;

  std::unique_ptr<uint8_t[]> abHeat; // Heat table to map temp to color

  // When diffusing the fire upwards, these control how much to blend in from the cells below (ie: downward neighbors)
  // You can tune these coefficients to control how quickly and smoothly the fire spreads

  static const uint8_t BlendSelf = 0;      // 2
  static const uint8_t BlendNeighbor1 = 1; // 3
  static const uint8_t BlendNeighbor2 = 1; // 2
  static const uint8_t BlendNeighbor3 = 0; // 1

  static const uint8_t BlendTotal = (BlendSelf + BlendNeighbor1 + BlendNeighbor2 + BlendNeighbor3);

  int CellCount() const { return LEDCount * CellsPerLED; }

public:

  FireFanEffectBase(CRGBPalette16 palette,
                    int ledCount,
                    int cellsPerLED = 1,
                    float cooling = 20,
                    uint8_t sparking = 100,
                    int sparks = 3,
                    int sparkHeight = 4,
                    PixelOrder order = Sequential,
                    bool breversed = false,
                    bool bmirrored = false,
                    bool bmulticolor = false,
                    uint8_t maxSparkTemp = 255)
  : EffectWithId<TEffect>("FireFanEffect"),
        Palette(palette),
        LEDCount(ledCount),
        CellsPerLED(cellsPerLED),
        Cooling(cooling),
        Sparks(sparks),
        SparkHeight(sparkHeight),
        Sparking(sparking),
        bReversed(breversed),
        bMirrored(bmirrored),
        Order(order),
        bMulticolor(bmulticolor),
        MaxSparkTemp(maxSparkTemp)
  {
    if (bMirrored)
      LEDCount = LEDCount / 2;
    abHeat = std::make_unique<uint8_t[]>(CellCount());
  }

  explicit FireFanEffectBase(const JsonObjectConst& jsonObject)
      : EffectWithId<TEffect>(jsonObject),
        Palette(jsonObject[PTY_PALETTE].as<CRGBPalette16>()),
        LEDCount(jsonObject[PTY_LEDCOUNT]),
        CellsPerLED(jsonObject[PTY_CELLSPERLED]),
        Cooling(jsonObject[PTY_COOLING]),
        Sparks(jsonObject[PTY_SPARKS]),
        SparkHeight(jsonObject[PTY_SPARKHEIGHT]),
        Sparking(jsonObject[PTY_SPARKING]),
        bReversed(jsonObject[PTY_REVERSED]),
        bMirrored(jsonObject[PTY_MIRORRED]),
        Order((PixelOrder)jsonObject[PTY_ORDER]),
        bMulticolor(jsonObject[PTY_MULTICOLOR] == 1),
        MaxSparkTemp(jsonObject[PTY_SPARKTEMP])
  {
    abHeat = std::make_unique<uint8_t[]>(CellCount());
  }

  bool SerializeToJSON(JsonObject& jsonObject) override
  {
    auto jsonDoc = CreateJsonDocument();

    JsonObject root = jsonDoc.to<JsonObject>();
    LEDStripEffect::SerializeToJSON(root);

    jsonDoc[PTY_PALETTE] = Palette;
    jsonDoc[PTY_LEDCOUNT] = LEDCount;
    jsonDoc[PTY_CELLSPERLED] = CellsPerLED;
    jsonDoc[PTY_COOLING] = Cooling;
    jsonDoc[PTY_SPARKS] = Sparks;
    jsonDoc[PTY_SPARKHEIGHT] = SparkHeight;
    jsonDoc[PTY_SPARKTEMP] = MaxSparkTemp;
    jsonDoc[PTY_SPARKING] = Sparking;
    jsonDoc[PTY_REVERSED] = bReversed;
    jsonDoc[PTY_MIRORRED] = bMirrored;
    jsonDoc[PTY_ORDER] = to_value(Order);
    jsonDoc[PTY_MULTICOLOR] = bMulticolor ? 1 : 0;

    return SetIfNotOverflowed(jsonDoc, jsonObject, __PRETTY_FUNCTION__);
  }

  CRGB GetBlackBodyHeatColorByte(uint8_t temp) const
  {
    return ColorFromPalette(Palette, temp, 255);
  }

  void Draw() override
  {
    FastLED.clear(false);
    DrawFire(Order);
  }

  size_t DesiredFramesPerSecond() const override
  {
    return 60;
  }

  virtual void DrawFire(PixelOrder order = Sequential)
  {
    // First cool each cell by a litle bit

    EVERY_N_MILLISECONDS(50)
    {
      for (int i = 0; i < CellCount(); i++)
      {
        float coolingAmount = random_range(0.0f, Cooling);
        abHeat[i] = ::max(0.0, abHeat[i] - (double) coolingAmount);
      }
    }

    EVERY_N_MILLISECONDS(20)
    {
      // Next drift heat up and diffuse it a little bit
      for (int i = 0; i < CellCount(); i++)
        abHeat[i] = min(255, (abHeat[i] * BlendSelf +
                              abHeat[(i + 1) % CellCount()] * BlendNeighbor1 +
                              abHeat[(i + 2) % CellCount()] * BlendNeighbor2 +
                              abHeat[(i + 3) % CellCount()] * BlendNeighbor3) /
                                 BlendTotal);
    }

    // Randomly ignite new sparks down in the flame kernel

    EVERY_N_MILLISECONDS(20)
    {
      for (int i = 0; i < Sparks; i++)
      {
        if (random(255) < Sparking)
        {
          int y = CellCount() - 1 - random(SparkHeight * CellsPerLED);
          abHeat[y] = ::min((long)MaxSparkTemp, abHeat[y] + random(0, MaxSparkTemp));
        }
      }
    }

    // Finally, convert heat to a color

    constexpr auto num_channels = max(1, NUM_CHANNELS);

    for (int i = 0; i < LEDCount; i++)
    {
      for (int iChannel = 0; iChannel < num_channels; iChannel++)
      {
        CRGB color = GetBlackBodyHeatColorByte(abHeat[i * CellsPerLED]);

        // If multicolor, we shift the hue based on the channel
        if (bMulticolor)
        {
            CHSV hsv = rgb2hsv_approximate(color);
                 hsv.hue += iChannel * (255/num_channels);
            color = hsv;
        }

        int j = (!bReversed || i > FAN_SIZE) ? i : LEDCount - 1 - i;
        uint x = GetFanPixelOrder(j, order);
        if (iChannel < FastLED.count() && x < FastLED[iChannel].size())
        {
            FastLED[iChannel][x] = color;

            if (bMirrored)
            {
                // Use bReversed here to match the reversal in the main index calculation
                size_t mirrorIdx = bReversed ? (2 * LEDCount - 1 - i) : LEDCount + i;
                if (mirrorIdx < FastLED[iChannel].size())
                    FastLED[iChannel][mirrorIdx] = color;
            }
        }

      }
    }
  }
};

class FireFanEffect : public FireFanEffectBase<FireFanEffect>
{
public:
    using FireFanEffectBase<FireFanEffect>::FireFanEffectBase;
};

class BlueFireFanEffect : public FireFanEffectBase<BlueFireFanEffect>
{
public:
  using FireFanEffectBase<BlueFireFanEffect>::FireFanEffectBase;

  virtual CRGB MapHeatToColor(uint8_t temperature, int iChannel = 0)
  {
    uint8_t t192 = round((temperature / 255.0) * 191);
    uint8_t heatramp = t192 & 0x3F; // 0..63
    heatramp <<= 2;                 // scale up to 0..252

    CHSV hsv(HUE_BLUE, 255, heatramp);
    CRGB rgb;
    hsv2rgb_rainbow(hsv, rgb);
    return rgb;
  }
};

class GreenFireFanEffect : public FireFanEffectBase<GreenFireFanEffect>
{
public:
  using FireFanEffectBase<GreenFireFanEffect>::FireFanEffectBase;
  virtual CRGB MapHeatToColor(uint8_t temperature, int iChannel = 0)
  {
    uint8_t t192 = round((temperature / 255.0) * 191);
    uint8_t heatramp = t192 & 0x3F; // 0..63
    heatramp <<= 2;                 // scale up to 0..252

    CHSV hsv(HUE_GREEN, 255, heatramp);
    CRGB rgb;
    hsv2rgb_rainbow(hsv, rgb);
    return rgb;
  }
};

class RGBRollAround : public EffectWithId<RGBRollAround>
{
private:
    int iRotate = 0;

public:
  using EffectWithId<RGBRollAround>::EffectWithId;

  virtual void DrawColor(CRGB color, int phase)
  {
    const int lineLen = FAN_SIZE;
    int maxPos = static_cast<int>(FastLED.size()) > lineLen ? (static_cast<int>(FastLED.size()) - lineLen) : 0;
    int q = beatsin16(24, 0, maxPos, 0, phase);
    DrawFanPixels(q, lineLen, color, BottomUp);
  }

  void Draw() override
  {
    FastLED.clear();
    DrawColor(CRGB::Red, 0);
    DrawColor(CRGB::Green, 16383);
    DrawColor(CRGB::Blue, 32767);
  }
};

class HueTest : public EffectWithId<HueTest>
{
private:

    int iRotate = 0;

public:
  using EffectWithId<HueTest>::EffectWithId;

  void Draw() override
  {
    FastLED.clear();
    const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
    int iFan = 0;
    for (int sat = 255; sat >= 0 && iFan < numFans; sat -= 32)
    {
      DrawFanPixels(0, FAN_SIZE, CRGB(CHSV(HUE_RED, sat, 255)), Sequential, iFan++);
    }
  }
};

class RingTestEffect : public EffectWithId<RingTestEffect>
{
  public:
  // ID provided by EffectWithId

    RingTestEffect() : EffectWithId<RingTestEffect>("Ring Test") {}
    explicit RingTestEffect(const JsonObjectConst& jsonObject) : EffectWithId<RingTestEffect>(jsonObject) {}

    void Draw() override
    {
      const int numFans = min<int>(NUM_FANS, _cLEDs / max(1, FAN_SIZE));
      for (int i = 0; i < numFans; i++)
      {
        for (int c = 0; c < NUM_RINGS; c++)
        {
          FillRingPixels(CRGB(CHSV(c * 16, 255, 255)), i, c);
        }
      }
    }
};

/*
 * Effects intended for a train-style lantern with concentric rings of 16/12/8/1
 */

// Lantern - A candle-like effect that flickers in the center of an LED disc
//           Inspired by a candle effect I saw done by carangil

class LanternParticle
{
  const int minPeturbation = 100;
  const int maxPeterbation = 3500;
  const int perterbationIncrement = 1;
  const int maxDeviation = 100;

  int centerX = maxDeviation / 2;
  int centerY = maxDeviation / 2;

  int velocityX = 0;
  int velocityY = 0;

  int pertub = minPeturbation;
  int perturbDirection = perterbationIncrement;

  float rotation = 0.0f;

protected:

  float distance(float x1, float y1, float x2, float y2)
  {
    return std::sqrt(std::pow(x1-x2, 2) + std::pow(y1 - y2, 2));
  }

  CRGB flameColor(int val)
  {
    val = min(val, 255);
    val = max(val, 0);

    return CRGB(val, val * .30, val * .05);
  }

  // Generate a vector of how bright each of the surrounding 8 LEDs on the unit circle should be

  std::vector<float> led_brightness(float wandering_x, float wandering_y)
  {
    const float sqrt2 = std::sqrt(2);

    const std::vector<std::pair<float, float>> unit_circle_coords = {
        {1, 0},
        { 1 / sqrt2,  1 / sqrt2},
        {0, 1},
        {-1 / sqrt2,  1 / sqrt2},
        {-1, 0},
        {-1 / sqrt2, -1 / sqrt2},
        {0, -1},
        { 1 / sqrt2, -1 / sqrt2}
    };

    std::vector<float> brightness_values;

    for (const auto& coord : unit_circle_coords) {
        float d = distance(wandering_x, wandering_y, coord.first, coord.second);
        float brightness = std::max(1.0f - d, 0.0f);
        brightness_values.push_back(brightness);
    }

    return brightness_values;
}

public:
  void Draw()
  {
    // random trigger brightness oscillation, if at least half uncalm

      int movx = 0;
      int movy = 0;

      if (pertub > (maxPeterbation / 2))
        if (random(2000) < 5)
          pertub = maxPeterbation; // occasional 'bonus' wind

      // random poke, intensity determined by uncalm value (0 is perfectly calm)

      movx = random(pertub >> 7) - (pertub >> 9);
      movy = random(pertub >> 7) - (pertub >> 9);

      // if reach most calm value, start moving towards uncalm
      if (pertub < minPeturbation)
        perturbDirection = perterbationIncrement;

      // if reach most uncalm value, start going towards calm
      if (pertub > maxPeterbation)
        perturbDirection = -perterbationIncrement;

      pertub += perturbDirection;

      // Move center of flame around by the current velocity

      centerX += movx + (velocityX / 7);
      centerY += movy + (velocityY / 7);

      // Enforce some range limits
      if (centerX < -maxDeviation)
      {
        centerX = -maxDeviation;
        velocityX *= -0.5;
      }

      if (centerX > maxDeviation)
      {
        centerX = maxDeviation;
        velocityX *= -0.5;
      }

      if (centerY < -maxDeviation)
      {
        centerY = -maxDeviation;
        velocityY *= -0.5;
      }

      if (centerY > maxDeviation)
      {
        centerY = maxDeviation;
        velocityY *= -0.5;
      }

      // Dampen the velocity down a fraction

      velocityX = (velocityX * 999) / 1000;
      velocityY = (velocityY * 999) / 1000;

      // Apply Hooke's law of spring motion to accelerate back towards rest/center

      velocityX -= centerX;
      velocityY -= centerY;


    rotation += 0.0;

    // Draw four outer pixels in second ring outwards.  We draw 1.05 to take advantage of the non-linear red response in
    // the second pixels (when drawn at 5%, the red will show up more, depending on color correction).

    float xRatio = ::map(centerX, 0.0f, maxDeviation, -1.0f, 1.0f);
    float yRatio = ::map(centerY, 0.0f, maxDeviation, -1.0f, 1.0f);

    auto brightness = led_brightness(xRatio, yRatio);
    for (int i = 0; i < 8; i++)
    {
      CRGB pixelColor = flameColor(static_cast<uint8_t>(std::clamp(255.0f * brightness[i], 0.0f, 255.0f)));
      pixelColor.fadeToBlackBy(static_cast<uint8_t>(std::clamp(255.0f * (3.0f - brightness[i]), 0.0f, 255.0f)));
      DrawRingPixels(i, 1, pixelColor, 0, 2, true);
    }

    // Now draw a center pixel which is dimmed proportional to the distance the center is from actual

    CRGB centerColor = CRGB(255, 12, 0);
    centerColor.fadeToBlackBy(static_cast<uint8_t>(std::clamp(distance(xRatio, yRatio, 0, 0) * 128.0f, 0.0f, 255.0f)));
    DrawRingPixels(0, 1.0, centerColor, 0, 3);

    debugV("X,Y = %f, %f\n", xRatio, yRatio);
  }
};

class LanternEffect : public EffectWithId<LanternEffect>
{
private:
  static const int _maxParticles = 1;
  LanternParticle _particles[_maxParticles];

public:
  LanternEffect() : EffectWithId<LanternEffect>("LanternEffect") {}

  explicit LanternEffect(const JsonObjectConst& jsonObject) : EffectWithId<LanternEffect>(jsonObject) {}

  size_t DesiredFramesPerSecond() const override
  {
    return 30;
  }

  void Draw() override
  {
    fadeAllChannelsToBlackBy(20);
    for (int i = 0; i < _maxParticles; i++)
      _particles[i].Draw();
  }
};
