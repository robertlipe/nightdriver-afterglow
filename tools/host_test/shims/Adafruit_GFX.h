//+--------------------------------------------------------------------------
//
// File:        Adafruit_GFX.h (host test shim)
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
//    Minimal Adafruit_GFX external-library base class shim for compiling
//    the real src/gfxbase.cpp and src/gfxhex.cpp on host.
//
//---------------------------------------------------------------------------

#pragma once

#include "Arduino.h"
#include "gfxfont.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

class Adafruit_GFX
{
protected:
    int16_t WIDTH = 0;
    int16_t HEIGHT = 0;
    int16_t _width = 0;
    int16_t _height = 0;
    int16_t cursor_x = 0;
    int16_t cursor_y = 0;
    uint16_t textcolor = 0xFFFF;
    uint16_t textbgcolor = 0x0000;
    uint8_t textsize_x = 1;
    uint8_t textsize_y = 1;
    uint8_t rotation = 0;
    bool wrap = true;
    const GFXfont* gfxFont = nullptr;

public:
    Adafruit_GFX(int16_t w, int16_t h) : WIDTH(w), HEIGHT(h), _width(w), _height(h) {}
    virtual ~Adafruit_GFX() = default;

    virtual void drawPixel(int16_t x, int16_t y, uint16_t color) = 0;

    virtual void startWrite() {}
    virtual void writePixel(int16_t x, int16_t y, uint16_t color) { drawPixel(x, y, color); }
    virtual void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
    {
        for (int16_t yy = y; yy < y + h; ++yy)
            for (int16_t xx = x; xx < x + w; ++xx)
                drawPixel(xx, yy, color);
    }
    virtual void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color)
    {
        writeFillRect(x, y, 1, h, color);
    }
    virtual void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color)
    {
        writeFillRect(x, y, w, 1, color);
    }
    virtual void writeLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
    {
        int dx = std::abs(x1 - x0);
        int dy = -std::abs(y1 - y0);
        int sx = x0 < x1 ? 1 : -1;
        int sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        for (;;)
        {
            drawPixel(x0, y0, color);
            if (x0 == x1 && y0 == y1)
                break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
    virtual void endWrite() {}

    virtual void fillScreen(uint16_t color) { writeFillRect(0, 0, _width, _height, color); }
    virtual void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) { writeFastVLine(x, y, h, color); }
    virtual void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) { writeFastHLine(x, y, w, color); }
    virtual void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) { writeFillRect(x, y, w, h, color); }
    virtual void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
    {
        writeFastHLine(x, y, w, color);
        writeFastHLine(x, static_cast<int16_t>(y + h - 1), w, color);
        writeFastVLine(x, y, h, color);
        writeFastVLine(static_cast<int16_t>(x + w - 1), y, h, color);
    }
    virtual void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) { writeLine(x0, y0, x1, y1, color); }
    virtual void drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
    {
        if (r < 0)
            return;
        int16_t f = 1 - r;
        int16_t ddF_x = 1;
        int16_t ddF_y = static_cast<int16_t>(-2 * r);
        int16_t x = 0;
        int16_t y = r;
        drawPixel(x0, static_cast<int16_t>(y0 + r), color);
        drawPixel(x0, static_cast<int16_t>(y0 - r), color);
        drawPixel(static_cast<int16_t>(x0 + r), y0, color);
        drawPixel(static_cast<int16_t>(x0 - r), y0, color);
        while (x < y)
        {
            if (f >= 0)
            {
                --y;
                ddF_y = static_cast<int16_t>(ddF_y + 2);
                f = static_cast<int16_t>(f + ddF_y);
            }
            ++x;
            ddF_x = static_cast<int16_t>(ddF_x + 2);
            f = static_cast<int16_t>(f + ddF_x);
            drawPixel(static_cast<int16_t>(x0 + x), static_cast<int16_t>(y0 + y), color);
            drawPixel(static_cast<int16_t>(x0 - x), static_cast<int16_t>(y0 + y), color);
            drawPixel(static_cast<int16_t>(x0 + x), static_cast<int16_t>(y0 - y), color);
            drawPixel(static_cast<int16_t>(x0 - x), static_cast<int16_t>(y0 - y), color);
            drawPixel(static_cast<int16_t>(x0 + y), static_cast<int16_t>(y0 + x), color);
            drawPixel(static_cast<int16_t>(x0 - y), static_cast<int16_t>(y0 + x), color);
            drawPixel(static_cast<int16_t>(x0 + y), static_cast<int16_t>(y0 - x), color);
            drawPixel(static_cast<int16_t>(x0 - y), static_cast<int16_t>(y0 - x), color);
        }
    }
    virtual void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
    {
        if (r < 0)
            return;
        const int r2 = static_cast<int>(r) * r;
        for (int16_t dy = static_cast<int16_t>(-r); dy <= r; ++dy)
            for (int16_t dx = static_cast<int16_t>(-r); dx <= r; ++dx)
                if (dx * dx + dy * dy <= r2)
                    drawPixel(static_cast<int16_t>(x0 + dx), static_cast<int16_t>(y0 + dy), color);
    }

    int16_t width() const { return _width; }
    int16_t height() const { return _height; }
    int16_t getCursorX() const { return cursor_x; }
    int16_t getCursorY() const { return cursor_y; }

    void setCursor(int16_t x, int16_t y) { cursor_x = x; cursor_y = y; }
    void setTextColor(uint16_t c) { textcolor = c; textbgcolor = c; }
    void setTextColor(uint16_t c, uint16_t bg) { textcolor = c; textbgcolor = bg; }
    void setTextSize(uint8_t s) { textsize_x = s > 0 ? s : 1; textsize_y = textsize_x; }
    void setTextSize(uint8_t sx, uint8_t sy) { textsize_x = sx > 0 ? sx : 1; textsize_y = sy > 0 ? sy : 1; }
    void setTextWrap(bool w) { wrap = w; }
    void setFont(const GFXfont* f = nullptr) { gfxFont = f; }
    void setRotation(uint8_t r) { rotation = r & 3; }

    void getTextBounds(const char* str, int16_t x, int16_t y,
                       int16_t* x1, int16_t* y1, uint16_t* w, uint16_t* h) const
    {
        const uint16_t len = str ? static_cast<uint16_t>(std::strlen(str)) : 0;
        if (x1) *x1 = x;
        if (y1) *y1 = y;
        if (w) *w = static_cast<uint16_t>(len * 6 * textsize_x);
        if (h) *h = static_cast<uint16_t>(8 * textsize_y);
    }

    void getTextBounds(const String& str, int16_t x, int16_t y,
                       int16_t* x1, int16_t* y1, uint16_t* w, uint16_t* h) const
    {
        getTextBounds(str.c_str(), x, y, x1, y1, w, h);
    }

    size_t print(const char* s)
    {
        if (!s) return 0;
        const size_t n = std::strlen(s);
        cursor_x = static_cast<int16_t>(cursor_x + n * 6 * textsize_x);
        return n;
    }

    size_t print(const String& s) { return print(s.c_str()); }
};
