#pragma once

#include "effectmanager.h"

// Derived from
// https://editor.soulmatelights.com/gallery/1895-agressivebouncingballs

class PatternSMGravityBalls : public EffectWithId<PatternSMGravityBalls>
{
  private:
    struct Ball {
        float posx;
        float posy;
        float velx;
        float vely;
        float accel;
    };

    static constexpr int COUNT = 7;
    std::array<Ball, COUNT> balls{};

    float newpos()
    {
        return 0.1F + 21.9F * (static_cast<float>(random(0, 1000)) / 1000.0f);
    }

    float newvel()
    {
        return 0.1F + 0.9F * (static_cast<float>(random(0, 1000)) / 1000.0f);
    }

  public:
    PatternSMGravityBalls() : EffectWithId<PatternSMGravityBalls>("Gravity Balls")
    {
    }

    PatternSMGravityBalls(const JsonObjectConst &jsonObject) : EffectWithId<PatternSMGravityBalls>(jsonObject)
    {
    }

    void Start() override
    {
        g()->Clear();
        for (auto & ball : balls)
        {
            ball.velx = (beatsin16(random(1, 2) + ball.vely, 0, MATRIX_WIDTH, MATRIX_HEIGHT) / (float)MATRIX_HEIGHT) + 0.1F;
            ball.vely = (beatsin16(5 + ball.vely, 0, MATRIX_WIDTH, MATRIX_HEIGHT) / (float)MATRIX_HEIGHT) + 0.5F;
            ball.posx = 1.01F + (static_cast<float>(MATRIX_HEIGHT) - 1.01F) * (static_cast<float>(random(0, 1000)) / 1000.0f);
            ball.posy = 1.0F + (static_cast<float>(MATRIX_WIDTH) - 1.0F) * (static_cast<float>(random(0, 1000)) / 1000.0f);
            ball.accel = 0.1F + 0.9F * (static_cast<float>(random(0, 1000)) / 1000.0f);
        }
    }

    void Draw() override
    {
        for (int i = 0; auto& ball : balls)
        {
            if (ball.posx < 1.0f || ball.posx > (float)MATRIX_WIDTH - 2.0f)
            {
                ball.velx = -ball.velx;
                if (ball.velx * ball.velx > 5.0f)
                {
                    ball.velx = newvel();
                }
                if (ball.posx < 0.0f || ball.posx > (float)MATRIX_WIDTH)
                {
                    ball.posx = newpos();
                }
            }
            if (ball.posy < 1.0f || ball.posy > (float)MATRIX_HEIGHT - 2.0f)
            {
                ball.vely = -ball.vely;
                if (ball.vely * ball.vely > 10.0f)
                {
                    ball.vely = newvel();
                }
                if (ball.posy < 0.0f || ball.posy > (float)MATRIX_HEIGHT)
                {
                    ball.posy = newpos();
                }
            }
            ball.vely += 0.1F;
            ball.posx = ball.posx - ball.velx + ball.accel;
            ball.posy = ball.posy - ball.vely - ball.accel;
            g()->drawPixelXYF_Wu(ball.posx, MATRIX_HEIGHT - ball.posy, ColorFromPalette(CloudColors_p, i * 80, 255, LINEARBLEND));
            ++i;
        }

        g()->blur2d(g()->leds, MATRIX_WIDTH, 0, MATRIX_HEIGHT, 0, 15);
        fadeAllChannelsToBlackBy(20);
    }
};
