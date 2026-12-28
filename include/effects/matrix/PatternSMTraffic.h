#pragma once

#include "effectmanager.h"


#include <cinttypes>

// Derived from https://editor.soulmatelights.com/gallery/1404-traffic

class PatternSMTraffic : public EffectWithId<PatternSMTraffic>
{
  private:
    uint8_t center;
    uint8_t centerY;
    uint8_t divider;

    CRGB light = CRGB(0xCFCF20);
    CRGB atr_light = CRGB(0xCFCF10);
    CRGB stop_light = CRGB(0x7F000F);
    CRGB atr_stop = CRGB(0x6F0008);
    CRGB color_force;
    CRGB color;

    uint8_t Speed = 20;  // 1-255  - this should be a UX setting.
    uint8_t Scale = 100; // 1-100  - this should be a UX setting.

    // несколько общих переменных и буферов, которые могут использоваться в любом
    // эффекте
    uint8_t hue; // постепенный сдвиг оттенка или какой-нибудь другой цикличный
                 // счётчик
    uint8_t deltaHue; // ещё пара таких же, когда нужно много
    uint8_t step; // какой-нибудь счётчик кадров или последовательностей операций
    uint8_t pcnt;       // какой-то счётчик какого-то прогресса
    uint8_t deltaValue; // просто повторно используемая переменная

    static constexpr std::array<std::array<uint32_t, 4>, 4> colors = {{// light |atr_light |stop_light|atr_stop
                                                                       {{0xCFCF20, 0xCFCF10, 0x7F000F, 0x6F0008}},
                                                                       {{0x5F5F5F, 0x5F5F3F, 0x00707F, 0x006060}},
                                                                       {{0x306F00, 0x306F05, 0x4F004F, 0x4F054F}},
                                                                       {{0xFFFFFF, 0xFFFFF5, 0xF0E68C, 0xF0E685}}}};

  public:
    PatternSMTraffic() : EffectWithId<PatternSMTraffic>("Traffic")
    {
    }

    PatternSMTraffic(const JsonObjectConst &jsonObject) : EffectWithId<PatternSMTraffic>(jsonObject)
    {
    }

    void Start() override
    {
        g()->Clear();
        deltaValue = 255U - Speed + 1U;
        step = deltaValue; // чтообы при старте эффекта сразу покрасить лампу
        hue = 0;
        center = floor(MATRIX_WIDTH * 0.5);
        centerY = floor(MATRIX_HEIGHT * 0.5);
        drawTrafficLight(hue, false);
    }

    // ============== Traffic ================
    //      © SlingMaster | by Alex Dovby
    //              EFF_TRAFFIC
    //                Traffic
    //---------------------------------------
    void drawTrafficLight(uint8_t sts, boolean swap_color)
    {
        uint8_t center = floor(MATRIX_WIDTH * 0.5);
        uint8_t centerY = floor(MATRIX_HEIGHT * 0.5);
        CRGB light_colorV = sts == 1 ? CRGB(CRGB::Green) : CRGB(CRGB::Red);
        CRGB light_colorH = sts == 0 ? CRGB(CRGB::Green) : CRGB(CRGB::Red);

        if (swap_color)
        {
            light_colorV = CRGB(CRGB::Yellow);
            light_colorH = CRGB(CRGB::Yellow);
        }

        g()->drawPixel(center + 4, centerY + 4, light_colorV);
        g()->drawPixel(center + 5, centerY + 5, light_colorV);
        g()->drawPixel(center - 4, centerY - 4, light_colorH);
        g()->drawPixel(center - 5, centerY - 5, light_colorH);

        g()->drawPixel(center, centerY + 1, CRGB(CRGB::Black));
        g()->drawPixel(center, centerY - 1, CRGB(CRGB::Black));
        g()->drawPixel(center - 1, centerY, CRGB(CRGB::Black));
        g()->drawPixel(center + 1, centerY, CRGB(CRGB::Black));

        if (sts == 1)
        {
            g()->drawPixel(center + 2, centerY + 1, CRGB(CRGB::Black));
            g()->drawPixel(center - 2, centerY - 1, CRGB(CRGB::Black));
        }
        else
        {
            g()->drawPixel(center - 1, centerY + 2, CRGB(CRGB::Black));
            g()->drawPixel(center + 1, centerY - 2, CRGB(CRGB::Black));
        }
    }

    void Draw() override
    {
        if (step >= deltaValue)
        {
            step = 0U;
            g()->Clear();
        }
        if (step % 120 == 0)
        {
            drawTrafficLight(hue, true);
        }

        if (step % 128 == 0)
        {
            hue++;
            if (hue > 1)
            {
                hue = 0;
            }
            drawTrafficLight(hue, false);
        }

        divider = floor((Scale - 1) / 25); // маштаб задает альтернативный цвет
        light = CRGB(colors[divider][0]);
        atr_light = CRGB(colors[divider][1]);
        stop_light = CRGB(colors[divider][2]);
        atr_stop = CRGB(colors[divider][3]);

        if (hue == 1)
        {
            // Green Traffic -------
            // [B] ****
            color_force = (divider == 0) ? CRGB(CRGB::Blue) : atr_stop;
            color = ((random8(2)) == 1   ? CRGB(CRGB::Black)
                     : (random8(2)) == 1 ? (random8(20) == 5 ? color_force : atr_stop)
                                         : stop_light);
            g()->drawPixel((center + 1), 0, color);

            // [T] ****
            color_force = (divider == 0) ? CRGB(CRGB::Blue) : atr_light;
            color = ((random8(2)) == 1   ? CRGB(CRGB::Black)
                     : (random8(2)) == 1 ? (random8(20) == 5 ? color_force : atr_light)
                                         : light);
            g()->drawPixel((center - 1), MATRIX_HEIGHT - 1, color);

            // [B] ****
            for (int y = (int)centerY - 2; y > 0; y--)
            {
                g()->drawPixel((center + 1), y, g()->getPixel((center + 1U), y - 1U));
            }
            if (g()->getPixel((center + 1U), centerY - 2) == atr_stop)
            {
                g()->drawPixel((center + 1), centerY - 1, light);
            }
            else
            {
                g()->drawPixel((center + 1), centerY, g()->getPixel((center + 1U), centerY - 2));
            }

            // [T] ****
            for (int y = centerY + 2; y < MATRIX_HEIGHT - 1; y++)
            {
                g()->drawPixel((center - 1), y, g()->getPixel((center - 1U), y + 1U));
            }
            if (g()->getPixel((center - 1U), centerY + 2) == atr_light)
            {
                g()->drawPixel((center - 1), centerY + 1, stop_light);
            }
            else
            {
                g()->drawPixel((center - 1), centerY, g()->getPixel((center - 1U), centerY + 2));
            }
        }
        else
        {
            // Red Traffic ---------
            // [R] ****
            color = ((random8(2)) == 1 ? CRGB(CRGB::Black) : (random8(2)) == 1 ? atr_stop : stop_light);
            g()->drawPixel((MATRIX_WIDTH - 1), centerY + 1, color);
            // [L] ****
            color = ((random8(2)) == 1   ? CRGB(CRGB::Black)
                     : (random8(2)) == 1 ? (random8(20) == 5 ? CRGB(CRGB::Blue) : atr_light)
                                         : light);
            g()->drawPixel(0, centerY - 1, color);

            // сдвигаем поток влево ---------- [TL] <==
            for (int x = center - 2; x < (MATRIX_WIDTH - 1); x++)
            {
                g()->drawPixel(x, centerY + 1, g()->getPixel(x + 1, centerY + 1));
            }
            if (g()->getPixel((center + 2U), centerY + 1) == atr_light)
            {
                g()->drawPixel((center + 1), centerY + 1, light);
            }
            else
            {
                g()->drawPixel((center), centerY + 1, g()->getPixel((center + 2U), centerY + 1));
            }

            // сдвигаем поток вправо ---------- [BR] ==>
            for (int x = center - 2; x > 0; x--)
            {
                g()->drawPixel(x, centerY - 1U, g()->getPixel(x - 1U, centerY - 1U));
            }
            if (g()->getPixel((center - 2U), centerY - 1) == atr_light)
            {
                g()->drawPixel((center - 1), centerY - 1, light);
            }
            else
            {
                g()->drawPixel((center), centerY - 1, g()->getPixel((center - 2U), centerY - 1));
            }
        }

        // *********
        // сдвигаем поток вверх -----------
        for (int y = MATRIX_HEIGHT - 1; y > centerY; y--)
        {
            g()->drawPixel((center + 1), y, g()->getPixel((center + 1U), y - 1U));
        }
        // сдвигаем поток вниз -----------
        for (int y = 0U; y < centerY; y++)
        {
            g()->drawPixel((center - 1), y, g()->getPixel((center - 1U), y + 1U));
        }
        // сдвигаем поток вправо ---------- [BR] ==>
        for (int x = MATRIX_WIDTH - 1; x > center; x--)
        {
            g()->drawPixel(x, centerY - 1U, g()->getPixel(x - 1U, centerY - 1U));
        }
        // сдвигаем поток влево ---------- [TL] <==
        for (int x = 0U; x < center; x++)
        {
            g()->drawPixel(x, centerY + 1, g()->getPixel(x + 1, centerY + 1));
        }
        // *********
        // LOG.printf_P(PSTR("Trafic | hue = %03d | divider = %01d | step =
        // %03d\n\r"), hue, divider,  step);
        // -------------------------------------
        step++;
    }
};
