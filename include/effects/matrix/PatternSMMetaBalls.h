#pragma once

#include "effectmanager.h"
#include "colordata.h"
#include <numeric>

// Derived from https://wokwi.com/projects/289218075224441356
// N Glowing balls in orbit around each other around a rotating plane.

class PatternSMMetaBalls : public EffectWithId<PatternSMMetaBalls>
{
  private:

    struct Ball
    {
        int x = 0;
        int y = 0;
    };

    std::array<Ball, 5> balls{};

    uint8_t dist(int x1, int y1, int x2, int y2)
    {
        int a = y2 - y1;
        int b = x2 - x1;
        a *= a;
        b *= b;
        //    uint8_t dist = 220 / (sqrt16(a + b) + 1);
        // Avoid a div/0 crash and uint16_t truncation in sqrt16 on >255px matrices.
        const float root = std::sqrt(static_cast<float>(a + b + 1));
        uint8_t dist = static_cast<uint8_t>(220.0f / std::max(1.0f, root));
        return dist;
    }

  public:

    PatternSMMetaBalls() : EffectWithId<PatternSMMetaBalls>("MetaBalls") {}
    PatternSMMetaBalls(const JsonObjectConst &jsonObject) : EffectWithId<PatternSMMetaBalls>(jsonObject) {}

    void Start() override
    {
        g()->Clear();
    }

    void Draw() override
    {
        for (size_t a = 0; auto& ball : balls)
        {
            ball.x = beatsin16(15 + static_cast<uint16_t>(a * 2), 0, MATRIX_WIDTH - 1, 0, static_cast<uint16_t>(a * 32));
            ball.y = beatsin16(18 + static_cast<uint16_t>(a * 2), 0, MATRIX_HEIGHT - 1, 0, static_cast<uint16_t>(a * 32));
            ++a;
        }
        for (int i = 0; i < MATRIX_WIDTH - 1; i++)
        {
            for (int j = 0; j < MATRIX_HEIGHT - 1; j++)
            {
                uint8_t sum = 0;
                for (const auto& ball : balls)
                {
                    sum = std::add_sat<uint8_t>(sum, dist(i, j, ball.x, ball.y));
                }
                // HeatColors2_p peaks with blue instead of white and looks nicer for this effect
                g()->leds[XY(i, j)] = ColorFromPalette(HeatColors2_p, sum + 220, 254, LINEARBLEND);
            }
        }

        g()->blur2d(g()->leds, MATRIX_WIDTH - 1, 0, MATRIX_HEIGHT - 1, 0, 32);
        fadeAllChannelsToBlackBy(10);
    }
};
