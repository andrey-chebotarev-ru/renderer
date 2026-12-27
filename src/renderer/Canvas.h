#pragma once

#include <format>

#include "common/Common.h"
#include "common/Font.h"
#include "common/Color.h"

#include "Framebuffer.h"

struct TextStyle
{
	color_t color = Color::white;
	
	color_t outline = Color::black;

	bool drawOutline = true;
};

enum class GradientDirection
{
	Horizontal,
	Vertical
};

class Canvas
{
public:

	explicit Canvas(Framebuffer& framebuffer)
		: framebuffer(framebuffer)
	{
		viewport = framebuffer.getViewport();
	}

    inline int getWidth() {
        return framebuffer.width;
    }

    inline int getHeight() {
        return framebuffer.height;
    }

	void setOrigin(int x, int y)
	{
		originX = x;
		originY = y;
	}

	void setViewport(const Rect2i& viewport)
	{
		this->viewport = viewport;
	}

	Rect2i getViewport()
	{
		return viewport;
	}

    void drawHLine(int x, int y, int width, color_t color);
	void drawHLine(int x, int y, int width, int thickness, color_t color);

    void drawVLine(int x, int y, int height, color_t color);
    void drawVLine(int x, int y, int height, int thickness, color_t color);

    void drawRect(const Rect2i& rect, color_t color);
    void drawFillRect(const Rect2i& rect, color_t color);
    void drawGradientRect(const Rect2i& rect, color_t startColor, color_t endColor, GradientDirection direction);

	template<bool drawOutline>
    void drawChar(uint8_t c, int posX, int posY, const ColorLUT& lut, const Font& font);

    void drawText(const std::string& text, int x, int y, const Font& font, const TextStyle& textStyle);

	template<typename... Args>
	void printf(int x, int y, const Font& font, const TextStyle& textStyle, std::format_string<Args...> format, Args&&... args)
	{
		std::string text = std::format(format, std::forward<Args>(args)...);

		drawText(text, x, y, font, textStyle);
	}

private:

	Framebuffer& framebuffer;
	int originX = 0, originY = 0;
	Rect2i viewport;
};