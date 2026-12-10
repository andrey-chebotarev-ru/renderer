#pragma once

#include <cstdint>

struct CharInfo
{
	uint16_t offset;
	uint16_t width;
};

struct Font
{
	int32_t width;
	int32_t height;
	int32_t rowCount;
	int32_t rowHeight;
	CharInfo chars[256];

	uint8_t* pixels;
	uint16_t palette[256];
};