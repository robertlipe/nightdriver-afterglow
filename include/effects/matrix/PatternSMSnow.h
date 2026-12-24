#pragma once

#include "effectmanager.h"

// Falling snowflakes for a 2D LED matrix (e.g. Mesmerizer 64x32).
//
// Each snowflake falls from the top (y=0) to the bottom (y=MATRIX_HEIGHT-1)
// with a slight sinusoidal horizontal drift.  Flakes are rendered with
// GFXBase::drawSafeFilledCircleF() for smooth sub-pixel Xiaolin Wu
// anti-aliasing: most are single sub-pixel dots (radius 0), with occasional
// larger round flakes (radius 1.0 - 1.5).  DimAll() each frame provides a
// soft fading trail.
//
// Contributed by Harrie (heidepiek).

class PatternSMSnow : public EffectWithId<PatternSMSnow>
{
  private:
    static constexpr size_t kMaxFlakes   = 36;
    static constexpr int    kAccumFrames = 10; // frames a flake rests at the bottom before resetting

    struct Snowflake
    {
        float   x = 0.0f;            // current X position (fractional for smooth horizontal drift)
        float   y = 0.0f;            // current Y position (fractional for smooth fall)
        float   speedY = 0.2f;       // fall rate in pixels per frame (0.15 - 0.45)
        float   driftPhase = 0.0f;   // current phase for sinusoidal horizontal sway (radians)
        float   driftSpeed = 0.04f;  // how quickly driftPhase advances each frame
        float   driftAmp   = 0.08f;  // peak horizontal drift in pixels per frame
        uint8_t brightness = 200;    // 160 - 255
        float   radius = 0.0f;       // 0.0 -> sub-pixel dot; 1.0-1.5 -> soft AA flake
        bool    resting = false;     // true while resting on the bottom row
        int     accumCounter = 0;    // frames spent resting at the bottom
    };

    std::array<Snowflake, kMaxFlakes> _flakes{};

    static void resetFlake(Snowflake& f)
    {
        // Stagger Y start positions so flakes don't all enter at once
        f.x            = static_cast<float>(random(MATRIX_WIDTH));
        f.y            = -static_cast<float>(random(MATRIX_HEIGHT));
        f.speedY       = 0.15f + (static_cast<float>(random8(100)) / 333.0f); // 0.15 - 0.45
        f.driftPhase   = static_cast<float>(random16(628)) / 100.0f;            // 0 - 2pi
        f.driftSpeed   = 0.03f + (static_cast<float>(random8(100)) / 1667.0f);  // 0.03 - 0.09 rad/frame
        f.driftAmp     = f.speedY * (0.2f + static_cast<float>(random8(100)) / 333.0f); // 20-50% of fall speed
        f.brightness   = random8(160, 255);
        // ~80% single sub-pixel dot, ~15% medium (r=1.0), ~5% large (r=1.5 -> ~3x3 AA ball)
        const uint8_t sizeRoll = random8(20);
        if (sizeRoll == 0)
            f.radius = 1.5f;
        else if (sizeRoll <= 3)
            f.radius = 1.0f;
        else
            f.radius = 0.0f;
        f.resting      = false;
        f.accumCounter = 0;
    }

    void drawFlake(const Snowflake& f) const
    {
        if (!g()->isValidPixel(static_cast<int>(f.x), static_cast<int>(f.y)))
            return;

        // Pale ice-blue: hue~148, low saturation, variable brightness
        const CRGB color = CHSV(148, 60, f.brightness);
        g()->drawSafeFilledCircleF(f.x, f.y, f.radius, color);
    }

  public:
    PatternSMSnow() : EffectWithId<PatternSMSnow>("Snow") {}
    PatternSMSnow(const JsonObjectConst& jsonObject) : EffectWithId<PatternSMSnow>(jsonObject) {}

    void Start() override
    {
        g()->Clear();
        for (auto& f : _flakes)
            resetFlake(f);
    }

    void Draw() override
    {
        // Dim previous frame so flakes leave a short fading trail
        g()->DimAll(210);

        for (auto& f : _flakes)
        {
            // Skip flakes that haven't entered the top of the matrix yet
            if (f.y < 0.0f)
            {
                f.y += f.speedY;
                continue;
            }

            if (f.resting)
            {
                // Rest at the bottom row for kAccumFrames, then recycle
                if (++f.accumCounter >= kAccumFrames)
                    resetFlake(f);
                drawFlake(f);
                continue;
            }

            // Update horizontal drift
            f.driftPhase += f.driftSpeed;
            f.x          += std::sinf(f.driftPhase) * f.driftAmp;

            // Wrap X so flakes never disappear off the sides
            if (f.x < 0.0f)
                f.x += static_cast<float>(MATRIX_WIDTH);
            if (f.x >= static_cast<float>(MATRIX_WIDTH))
                f.x -= static_cast<float>(MATRIX_WIDTH);

            // Advance downward
            f.y += f.speedY;

            if (f.y >= static_cast<float>(MATRIX_HEIGHT))
            {
                f.y = static_cast<float>(MATRIX_HEIGHT - 1);
                f.resting = true;
                f.accumCounter = 1;
            }

            drawFlake(f);
        }
    }
};
