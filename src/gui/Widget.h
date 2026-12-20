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
		: size(1), color(Color::black) {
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
};

class Widget
{
public:

	explicit Widget()
		: margin(0), padding(0) {
	}

	void setRect(const Rect2i& rect) {
		localRect = rect;
	}

	void setPos(int x, int y)
	{
		localRect.x = x;
		localRect.y = y;
	}

	void setSize(int width, int height)
	{
		localRect.w = width;
		localRect.h = height;
	}

	void layout(Rect2i parentRect, Rect2i parentViewport);

	void draw(Canvas canvas);

	void addChild(int x, int y, Widget* widget);

	void onEvent(int x, int y, bool down);

	Widget* get(int x, int y);

	bool checkPoint(int x, int y);

	virtual void onMouseButtonDown(int x, int y);
	virtual void onMouseButtonUp(int x, int y);

	std::function<void()> onClick;


	Insets<int> margin;
	Insets<int> padding;

	Border border;

	color_t backgroundColor = Color::white;

	bool showBorder = true;
	bool showBackground = true;


	

protected:

	virtual void drawBackground(Canvas& canvas, int width, int height);
	virtual void drawBorder(Canvas& canvas, int width, int height);
	virtual void drawContent(Canvas& canvas, int width, int height);

	

private:

	Rect2i localRect;

	Rect2i absoluteRect;
	Rect2i contentRect;
	Rect2i widgetViewport;
	Rect2i contentViewport;

	Widget* parent = nullptr;

	bool visible = true;
	bool contentVisible = true;

	std::vector<Widget*> children;
};