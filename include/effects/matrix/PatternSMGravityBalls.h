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
        for (int i = 0; i < COUNT; i++)
        {
            if (balls[i].posx < 1.0f || balls[i].posx > (float)MATRIX_WIDTH - 2.0f)
            {
                balls[i].velx = -balls[i].velx;
                if (balls[i].velx * balls[i].velx > 5.0f)
                {
                    balls[i].velx = newvel();
                }
                if (balls[i].posx < 0.0f || balls[i].posx > (float)MATRIX_WIDTH)
                {
                    balls[i].posx = newpos();
                }
            }
            if (balls[i].posy < 1.0f || balls[i].posy > (float)MATRIX_HEIGHT - 2.0f)
            {
                balls[i].vely = -balls[i].vely;
                if (balls[i].vely * balls[i].vely > 10.0f)
                {
                    balls[i].vely = newvel();
                }
                if (balls[i].posy < 0.0f || balls[i].posy > (float)MATRIX_HEIGHT)
                {
                    balls[i].posy = newpos();
                }
            }
            balls[i].vely += 0.1F;
            balls[i].posx = balls[i].posx - balls[i].velx + balls[i].accel;
            balls[i].posy = balls[i].posy - balls[i].vely - balls[i].accel;
            g()->drawPixelXYF_Wu(balls[i].posx, MATRIX_HEIGHT - balls[i].posy, ColorFromPalette(CloudColors_p, i * 80, 255, LINEARBLEND));
        }

        g()->blur2d(g()->leds, MATRIX_WIDTH, 0, MATRIX_HEIGHT, 0, 15);
        fadeAllChannelsToBlackBy(20);
    }
};
