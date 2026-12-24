#pragma once

#include <functional>

#include "common/Common.h"
#include "common/Color.h"
#include "common/Rect.h"

#include "renderer/Canvas.h"

constexpr color_t windowBackground = 0xC618;

constexpr color_t borderColorLight = 0xE71C;
constexpr color_t borderColorDark = 0x4208;

constexpr color_t buttonBackgroundColor = 0xAD55;
constexpr color_t buttonPressedBackgroundColor = 0x9492;

constexpr color_t inputBackroundColor = 0xE71C;

int calculateTextWidth(const std::string& text, const Font& font);

template <typename T>
struct Insets
{
	T left;
	T right;
	T top;
	T bottom;

	explicit Insets(T val)
		: left(val), right(val), top(val), bottom(val) {
	}

	explicit Insets(T left, T right, T top, T bottom)
		: left(left), right(right), top(top), bottom(bottom) {
	}
};

struct Border
{
	Insets<int> size; // Пока не используется
	Insets<color_t> color;

	explicit Border()
		: size(0), color(Color::black) {
	}

	void setColor(color_t topLeft, color_t bottomRight)
	{
		this->color.left = topLeft;
		this->color.right = bottomRight;
		this->color.top = topLeft;
		this->color.bottom = bottomRight;
	}

	void setColor(color_t color)
	{
		this->color.left = color;
		this->color.right = color;
		this->color.top = color;
		this->color.bottom = color;
	}

	void setSize(int size)
	{
		this->size.left = size;
		this->size.right = size;
		this->size.top = size;
		this->size.bottom = size;
	}
};

enum class WidgetType
{
	Default,
	WindowHeader,
	Button,
};

enum class HAlignment
{
	Left,
	Center,
	Right
};

enum class VAlignment
{
	Top,
	Center,
	Bottom
};

class Widget
{
public:

	explicit Widget(WidgetType type = WidgetType::Default)
		: margin(0), padding(0), type(type) {
	}

	void setRect(const Rect2i& rect) {
		localRect = rect;
	}

	void setPos(int x, int y)
	{
		localRect.x = x;
		localRect.y = y;
	}

	void setRelativePos(int x, int y) {
		localRect.x += x;
		localRect.y += y;
	}

	Rect2i getRect() const {
		return localRect;
	}

	void setSize(int width, int height)
	{
		localRect.w = width;
		localRect.h = height;
	}

	WidgetType getType() const {
		return type;
	}

	void layout(Rect2i parentRect, Rect2i parentViewport);

	void draw(Canvas canvas);

	void addChild(int x, int y, Widget* widget, HAlignment hAlign = HAlignment::Left, VAlignment vAlign = VAlignment::Top);

	void onEvent(int x, int y, bool down);

	Widget* hitTest(int x, int y);

	bool pointInside(int x, int y);

	virtual void onMouseButtonDown(int x, int y);
	virtual void onMouseButtonUp(int x, int y);
	virtual void onMouseEnter();
	virtual void onMouseLeave();

	Insets<int> margin;
	Insets<int> padding;

	Border border;

	color_t backgroundColor = Color::white;

	bool showBackground = true;
	bool mouseTransparent = false;

protected:

	virtual void drawBackground(Canvas& canvas, int width, int height);
	virtual void drawBorder(Canvas& canvas, int width, int height);
	virtual void drawContent(Canvas& canvas, int width, int height);

	

private:

	Rect2i localRect;

	Rect2i absoluteRect;
	Rect2i clientRect;
	Rect2i contentRect;

	Rect2i widgetViewport;
	Rect2i contentViewport;

	Widget* parent = nullptr;

	bool visible = true;
	bool contentVisible = true;

	std::vector<Widget*> children;

	WidgetType type;
};