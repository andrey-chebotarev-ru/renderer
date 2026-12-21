#include "Color.h"

#include <SDL3/SDL.h>

const color_t Color::white = 0xFFFF;
const color_t Color::black = 0x00;
const color_t Color::red = 0xF800;
const color_t Color::green = 0x07E0;
const color_t Color::blue = 0x001F;
const color_t Color::gray = 0x8410;

std::unordered_map<color_t, ColorLUT> Color::lutMap;

Color::Color()
{
	r = SDL_rand(256);
	g = SDL_rand(256);
	b = SDL_rand(256);
	a = 255;
}



inline color_t Color::modulate(color_t color, uint8_t light)
{
	uint32_t rb = color & 0xF81F;
	uint32_t g = color & 0x07E0;

	uint32_t l = light;

	rb = ((rb * l) >> 8) & 0xF81F;
	g = ((g * l) >> 8) & 0x07E0;

	return rb | g;
}

const ColorLUT Color::generateLut(color_t src, color_t outline)
{
	if (auto it = lutMap.find(src); it != lutMap.end()) {
		return it->second;
	}

	ColorLUT lut;

	for (int i = 0; i < 256; i++) {
		lut.table[i] = modulate(src, i);
	}

	lut.table[32] = outline;

	lutMap[src] = lut;

	return lut;
}

inline color_t Color::getOutlineColor(color_t color)
{
	int r = ((color >> 11) & 31) * 255 / 31;
	int g = ((color >> 5) & 63) * 255 / 63;
	int b = (color & 31) * 255 / 31;

	int luminance = (77 * r + 150 * g + 29 * b) >> 8;

	return luminance >= 128 ? 0x0000 : 0xFFFF;
}

//  R G B 888 -> RGB565
inline color_t Color::packRGB888(uint8_t r, uint8_t g, uint8_t b)
{
	return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

// R G B 565 -> RGB565
inline color_t Color::packRGB565(uint8_t r, uint8_t g, uint8_t b)
{
	return ((r << 11) | (g << 5) | b);
}


inline void Color::unpack(color_t src, uint8_t& r, uint8_t& g, uint8_t& b)
{
	r = (src >> 11) & 31;
	g = (src >> 5) & 63;
	b = src & 31;
}

color_t Color::lerp(color_t startColor, color_t endColor, float t)
{
	uint8_t r1, g1, b1;
	uint8_t r2, g2, b2;

	unpack(startColor, r1, g1, b1);
	unpack(endColor, r2, g2, b2);

	uint8_t r = r1 + (r2 - r1) * t + 0.5f;
	uint8_t g = g1 + (g2 - g1) * t + 0.5f;
	uint8_t b = b1 + (b2 - b1) * t + 0.5f;

	return packRGB565(r, g, b);
}