#pragma once

#include <cstdint>
#include <assert.h>

struct CharInfo
{
	uint16_t offset;
	uint16_t width;
};

struct Font
{
	uint16_t charHeight = 0;
	
	CharInfo chars[256];

	uint16_t tableWidth = 0;
	uint16_t tableHeight = 0;

	uint8_t* table = nullptr;

	~Font()
	{
		if (table != nullptr) {
			std::free(table);
		}
	}

	static void setup(Font& font, uint16_t width, uint16_t height, uint16_t charHeight, const CharInfo* chars, uint8_t* idxs, uint8_t* palette)
	{
		font.charHeight = charHeight;
		font.tableWidth = width;
		font.tableHeight = height;

		assert(chars != nullptr);
		assert(idxs != nullptr);
		assert(palette != nullptr);

		std::memcpy(font.chars, chars, 256 * sizeof(CharInfo));

		font.table = reinterpret_cast<uint8_t*>(std::malloc(width * height));

		assert(font.table != nullptr);

		const int tableSize = width * height;

		for (int i = 0; i < tableSize; i++) {
			
			font.table[i] = palette[idxs[i] * 3];
		}
	}
};