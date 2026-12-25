#pragma once

#include <vector>
#include <unordered_map>

#include "Common.h"

struct ColorLUT
{
    color_t table[256];
};

struct Color
{

    union {
        struct {
            uint8_t r, g, b, a;
        };
        uint32_t val;
    };

    Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) : r(r), g(g), b(b), a(a) {}

    Color();

    static Color getDebugColor(int idx)
    {
        Color color;

        color.r = (idx * 97) % 256;
        color.g = (idx * 57) % 256;
        color.b = (idx * 23) % 256;
        color.a = 255;

        return color;
    }

    static const color_t white;
    static const color_t black;
    static const color_t red;
    static const color_t green;
    static const color_t blue;
    static const color_t gray;

    static std::unordered_map<color_t, ColorLUT> lutMap;

    
    static inline pixel_t modulate(color_t color, uint8_t light);
    static const ColorLUT generateLut(color_t src, color_t outline = Color::black);
    static inline color_t getOutlineColor(color_t color);
    static inline pixel_t packRGB888(uint8_t r, uint8_t g, uint8_t b);
    static inline pixel_t packRGB565(uint8_t r, uint8_t g, uint8_t b);
    static inline void unpack(color_t src, uint8_t& r, uint8_t& g, uint8_t& b);
    static color_t lerp(color_t a, color_t b, float t);
};

