#pragma once

#include "effectmanager.h"

// Derived from https://editor.soulmatelights.com/gallery/388-fire2021

class PatternSMFire2021 : public EffectWithId<PatternSMFire2021>
{
  private:
    uint8_t Speed = 150; // 1-252 ...why is not 255?! // Setting
    uint8_t Scale = 9;   // 1-99 is palette and scale // Setting

    uint8_t pcnt;              // какой-то счётчик какого-то прогресса
    uint8_t deltaValue;        // просто повторно используемая переменная
    uint16_t ff_x {0} , ff_y {0} , ff_z {0} ; // большие счётчики
    uint8_t step; // какой-нибудь счётчик кадров или последовательностей операций

  public:
    PatternSMFire2021() : EffectWithId<PatternSMFire2021>("Fireplace") {}
    PatternSMFire2021(const JsonObjectConst &jsonObject) : EffectWithId<PatternSMFire2021>(jsonObject) {}

    void Start() override
    {
        g()->Clear();
        if (Scale > 100U)
            Scale = 100U; // чтобы не было проблем при прошивке без очистки памяти
        deltaValue = (((Scale - 1U) % 11U + 1U));
        step = ::map(Speed * Speed, 1U, 65025U, (deltaValue - 1U) / 2U + 1U,
                   deltaValue * 18U + 44); // корректируем скорость эффекта в наш диапазон допустимых
        // deltaValue = (((Scale - 1U) % 11U + 2U) << 4U); // ширина языков пламени
        // (масштаб шума Перлина)
        deltaValue = 0.7f * deltaValue * deltaValue + 31.3f; // ширина языков пламени (масштаб шума Перлина)
        pcnt = ::map(step, 1U, 255U, 20U, 128U); // nblend 3th param
    }

    void Draw() override
    {
        constexpr int yScale = 255 / MATRIX_HEIGHT;
        ff_x += step; // static uint32_t t += speed;
        for (int x = 0; x < MATRIX_WIDTH; x++)
        {
            const int xOffset = x * deltaValue;
            for (int y = 0; y < MATRIX_HEIGHT; y++)
            {
                int16_t Bri = inoise8(xOffset, (y * deltaValue) - ff_x, ff_z) - (y * yScale);
                uint8_t Col = Bri; // inoise8(x * deltaValue, (y * deltaValue) - ff_x, ff_z) - (y * (255 / MATRIX_HEIGHT));
                if (Bri < 0)
                    Bri = 0;
                else if (Bri > 0)
                    Bri = std::min<int16_t>(255, 256 - (Bri * 0.2f));

                // Get the flame color using the black body radiation approximation, but when the palette is paused
                // we make flame in that base color instead of the normal red
                // NightDriver mod - invert Y argument.

                nblend(g()->leds[XY(x, MATRIX_HEIGHT - 1 - y)], GetBlackBodyHeatColor(Col * (1.0f / 255.0f), g()->ColorFromCurrentPalette(0, Bri)).fadeToBlackBy(255 - Bri), pcnt);
            }
        }

        if (!random8())
            ff_z++;
    }
};
