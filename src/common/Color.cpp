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

inline color_t Color::toRGB565(uint8_t r, uint8_t g, uint8_t b)
{
	return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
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

const ColorLUT Color::generateLut(color_t src)
{
	if (auto it = lutMap.find(src); it != lutMap.end()) {
		return it->second;
	}

	ColorLUT lut;

	for (int i = 0; i < 256; i++) {
		lut.table[i] = modulate(src, i);
	}

	lut.table[32] = Color::getOutlineColor(src);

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