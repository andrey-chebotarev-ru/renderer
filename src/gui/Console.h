#pragma once

#include "common/Timer.h"

#include "renderer/Rasterizer.h"

class Console
{
public:

	explicit Console(Rasterizer& rasterizer, const Font& font)
		: rasterizer(rasterizer), font(font) {
	}

	void input(const std::string& text);
	void backspace();
	void draw();

private:

	Rasterizer& rasterizer;
	const Font& font;

	std::string inputText;
};