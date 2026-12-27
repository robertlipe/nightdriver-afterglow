#pragma once

//+--------------------------------------------------------------------------
//
// File: PatternFlipClock.h
//
// NightDriverStrip custom effect
//
// Description:
//
//   Split-flap ("flip clock") style HH:MM clock for HUB75 matrices.
//   Each digit is drawn as a big 7-segment block. When a digit changes,
//   its top half is clipped down to the horizontal center line ("hinge")
//   and back up again, simulating the classic mechanical flap flip.
//   The bottom half updates to the new digit immediately, as it would on
//   a real split-flap display.
//
//   Tuned for 64x32 HUB75 panels.
//
//   Contributed by Harrie (heidepiek).
//
//---------------------------------------------------------------------------

#include "effectmanager.h"

class PatternFlipClock : public EffectWithId<PatternFlipClock>
{
  private:
    static constexpr size_t NUM_DIGITS = 4;

    static constexpr uint8_t SEG_A = 0x01;
    static constexpr uint8_t SEG_B = 0x02;
    static constexpr uint8_t SEG_C = 0x04;
    static constexpr uint8_t SEG_D = 0x08;
    static constexpr uint8_t SEG_E = 0x10;
    static constexpr uint8_t SEG_F = 0x20;
    static constexpr uint8_t SEG_G = 0x40;

    static constexpr float FLIP_SPEED       = 0.03f;
    static constexpr float CATCHUP_SPEED    = 0.15f;
    static constexpr int   SEG_THICKNESS    = 2;
    static constexpr int   HINGE_GAP        = 1;
    static constexpr int   BLANK_DIGIT      = 10;   // Empty flap (no leading zero in 12h mode)

    struct DigitState
    {
        int cur = 0;
        int next = 0;
        bool flipping = false;
        float progress = 0.0f;
    };

    std::array<DigitState, NUM_DIGITS> _digits{};

    static constexpr uint8_t DigitSegments(int digit)
    {
        switch (digit)
        {
            case 0: return SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F;
            case 1: return SEG_B | SEG_C;
            case 2: return SEG_A | SEG_B | SEG_G | SEG_E | SEG_D;
            case 3: return SEG_A | SEG_B | SEG_G | SEG_C | SEG_D;
            case 4: return SEG_F | SEG_G | SEG_B | SEG_C;
            case 5: return SEG_A | SEG_F | SEG_G | SEG_C | SEG_D;
            case 6: return SEG_A | SEG_F | SEG_G | SEG_E | SEG_C | SEG_D;
            case 7: return SEG_A | SEG_B | SEG_C;
            case 8: return SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G;
            case 9: return SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G;
            default: return 0;
        }
    }

    static bool Is24Hour()
    {
        return g_ptrSystem->GetDeviceConfig().Use24HourClock();
    }

    static std::array<int, NUM_DIGITS> TimeDigits(const struct tm & t, bool use24h)
    {
        int hour = t.tm_hour;
        if (!use24h)
        {
            hour %= 12;
            if (hour == 0)
                hour = 12;                  // 00:xx = 12 AM, 12:xx = 12 PM
        }

        const int tens = (!use24h && hour < 10) ? BLANK_DIGIT : hour / 10;
        return { tens, hour % 10, t.tm_min / 10, t.tm_min % 10 };
    }

    // Next flap while catching up. The blank flap is not part of the 0-9 cycle,
    // so go to it directly, otherwise the digit would keep flipping forever.
    static int NextFlap(int cur, int target)
    {
        return (target == BLANK_DIGIT) ? BLANK_DIGIT : (cur + 1) % 10;
    }

    // "AM" or "PM" in a tiny 3x5 pixel font, each row is 3 bits
    void DrawAmPm(int x, int y, bool pm)
    {
        static constexpr std::array<uint8_t, 5> A = { 2, 5, 7, 5, 5 };
        static constexpr std::array<uint8_t, 5> P = { 7, 5, 7, 4, 4 };
        static constexpr std::array<uint8_t, 5> M = { 5, 7, 7, 5, 5 };
        const std::array<const uint8_t *, 2> letters = { pm ? P.data() : A.data(), M.data() };
        const uint16_t color = Color(CRGB(255, 255, 255));

        for (int i = 0; i < 2; i++)
            for (int row = 0; row < 5; row++)
                for (int col = 0; col < 3; col++)
                    if (letters[i][row] & (4 >> col))
                        g()->drawPixel(x + i * 4 + col, y + row, color);
    }

    uint16_t Color(const CRGB & c)
    {
        return g()->to16bit(c);
    }

    void FillRectClipped(int x, int y, int w, int h, uint16_t color, int clipTop, int clipBottom)
    {
        int y1 = std::max(y, clipTop);
        int y2 = std::min(y + h, clipBottom);
        if (w <= 0 || y2 <= y1)
            return;
        g()->fillRect(x, y1, w, y2 - y1, color);
    }

    void DrawSegments(int x, int y, int w, int h, int digit, uint16_t color,
                      int clipTop = INT32_MIN, int clipBottom = INT32_MAX)
    {
        if (digit < 0 || digit > 9)
            return;

        const uint8_t segs = DigitSegments(digit);
        const int t    = SEG_THICKNESS;
        const int gp   = HINGE_GAP;
        const int midY = y + h / 2;
        const int vLen = h / 2 - t - gp;

        if (vLen <= 0)
            return;

        x += 2;
        y += 2;
        w -= 4;
        h -= 4;

        if (segs & SEG_A) FillRectClipped(x + t,     y,         w - 2 * t, t,    color, clipTop, clipBottom);
        if (segs & SEG_D) FillRectClipped(x + t,     y + h - t, w - 2 * t, t,    color, clipTop, clipBottom);

        if (segs & SEG_F) FillRectClipped(x,         y + t,     t,         vLen, color, clipTop, clipBottom);
        if (segs & SEG_B) FillRectClipped(x + w - t, y + t,     t,         vLen, color, clipTop, clipBottom);

        if (segs & SEG_E) FillRectClipped(x,         midY + gp, t,         vLen, color, clipTop, clipBottom);
        if (segs & SEG_C) FillRectClipped(x + w - t, midY + gp, t,         vLen, color, clipTop, clipBottom);

        if (segs & SEG_G)
        {
            if (clipTop < midY)
                FillRectClipped(x + t, midY - t, w - 2 * t, t - 1, color, clipTop, midY - 1);
            if (clipBottom > midY)
                FillRectClipped(x + t, midY + 1, w - 2 * t, t - 1, color, midY + 1, clipBottom);
        }
    }

    void DrawHinge(int x, int midY, int w)
    {
        const uint16_t frameWhite = Color(CRGB(255, 255, 255));

        // De gitzwarte snede snijdt nu prachtig door het grijze vlak heen!
        g()->drawLine(x + 1, midY, x + w - 2, midY, BLACK16);

        // De mechanische pinnetjes aan de zijkant
        g()->drawPixel(x, midY, frameWhite);
        g()->drawPixel(x + w - 1, midY, frameWhite);
    }

    void DrawFlipDigit(int x, int y, int w, int h, const DigitState& d)
    {
        const uint16_t fg     = Color(CRGB(255, 255, 255)); // Helder wit cijfer
        const uint16_t fgDim  = Color(CRGB(40, 40, 40));    // Donkerder grijs voor de vallende flap schaduw
        const uint16_t white  = Color(CRGB(255, 255, 255)); // Helder wit buitenkader
        const uint16_t flapBg = Color(CRGB(90, 90, 90));    // Stevige middengrijze achtergrond

        const int midY = y + h / 2;

        g()->fillRect(x + 1, y + 1, w - 2, h - 2, flapBg);
        g()->drawRect(x, y, w, h, white);

        if (!d.flipping)
        {
            DrawSegments(x, y, w, h, d.cur, fg);
            DrawHinge(x, midY, w);
            return;
        }

        // Quadratic easing for gravity-like flap acceleration
        const float p = d.progress * d.progress;
        const int halfH = h / 2;

        if (p < 0.5f)
        {
            // Phase 1: old top half falls down to the hinge
            const float stageP = p / 0.5f;
            const int curH = static_cast<int>(halfH * (1.0f - stageP));

            if (curH > 0)
                DrawSegments(x, y, w, h, d.cur, fg, midY - curH, midY);

            DrawSegments(x, y, w, h, d.next, fg, midY, y + h);
        }
        else
        {
            // Phase 2: shadow flap falls over the new bottom half
            const float stageP = (p - 0.5f) / 0.5f;
            const int curH = static_cast<int>(halfH * stageP);

            DrawSegments(x, y, w, h, d.next, fg, y, midY);
            DrawSegments(x, y, w, h, d.next, fg, midY, y + h);

            if (curH > 0)
                DrawSegments(x, y, w, h, d.cur, fgDim, midY, midY + curH);
        }

        DrawHinge(x, midY, w);
    }

    void DrawColon(int x, int y, int h, bool visible)
    {
        if (!visible)
            return;

        const uint16_t color = Color(CRGB(255, 255, 255));
        const int midY = y + h / 2;

        g()->fillRect(x, midY - 5, 2, 2, color);
        g()->fillRect(x, midY + 3, 2, 2, color);
    }

  public:
    PatternFlipClock() : EffectWithId<PatternFlipClock>("Flip Clock") {}
    PatternFlipClock(const JsonObjectConst & jsonObject) : EffectWithId<PatternFlipClock>(jsonObject) {}

    bool ShouldShowTitle() const { return false; }
    size_t DesiredFramesPerSecond() const override { return 30; }
    bool RequiresDoubleBuffering() const override { return false; }

    void Start() override
    {
        const time_t rawNow = time(nullptr);
        struct tm localNow = {};
        localtime_r(&rawNow, &localNow);

        const auto target = TimeDigits(localNow, Is24Hour());

        // Start each digit a staggered few flaps behind so they clatter into place
        for (size_t i = 0; i < _digits.size(); i++)
        {
            const int backSteps = 4 + static_cast<int>(i);
            DigitState& d = _digits[i];
            d.cur = (target[i] - backSteps + 10) % 10;
            d.next = NextFlap(d.cur, target[i]);
            d.flipping = true;
            d.progress = 0.0f;
        }
    }

    void Draw() override
    {
        g()->fillScreen(BLACK16);

        constexpr int digitW  = 13;
        // In 12h mode the flaps are 2 pixels lower to make room for AM/PM
        const bool use24h  = Is24Hour();
        const int  digitH  = use24h ? 26 : 24;
        const int  usedH   = use24h ? digitH : digitH + 6;   // flaps + gap + AM/PM
        const int  y0      = (MATRIX_HEIGHT > usedH) ? (MATRIX_HEIGHT - usedH) / 2 : 0;
        constexpr int xOffset = (MATRIX_WIDTH > 64) ? (MATRIX_WIDTH - 64) / 2 : 0;
        constexpr std::array<int, NUM_DIGITS> xPos = { 1 + xOffset, 15 + xOffset, 36 + xOffset, 50 + xOffset };
        constexpr int xColon  = 31 + xOffset;

        const time_t rawNow = time(nullptr);
        struct tm localNow = {};
        localtime_r(&rawNow, &localNow);

        const auto newDigits = TimeDigits(localNow, use24h);

        for (size_t i = 0; i < _digits.size(); i++)
        {
            DigitState& d = _digits[i];
            if (d.flipping)
            {
                const float speed = (d.next == newDigits[i]) ? FLIP_SPEED : CATCHUP_SPEED;
                d.progress += speed;
                if (d.progress >= 1.0f)
                {
                    d.cur = d.next;
                    if (d.cur != newDigits[i])
                    {
                        d.next     = NextFlap(d.cur, newDigits[i]);
                        d.progress = 0.0f;
                    }
                    else
                    {
                        d.flipping = false;
                    }
                }
            }
            else if (newDigits[i] != d.cur)
            {
                d.next     = newDigits[i];
                d.flipping = true;
                d.progress = 0.0f;
            }

            DrawFlipDigit(xPos[i], y0, digitW, digitH, d);
        }

        const bool colonVisible = (millis() % 1000) < 500;
        DrawColon(xColon, y0, digitH, colonVisible);

        if (!use24h)
            DrawAmPm(xColon - 2, y0 + digitH + 1, localNow.tm_hour >= 12);
    }
};
