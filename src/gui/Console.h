#pragma once

#include "common/Rect.h"
#include "common/Timer.h"

#include "renderer/Canvas.h"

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

constexpr color_t windowBackground = 0xC618;

constexpr color_t borderColorLight = 0xE71C;
constexpr color_t borderColorDark = 0x4208;

constexpr color_t buttonBackgroundColor = 0xAD55;
constexpr color_t buttonPressedBackgroundColor = 0x9492;

constexpr color_t inputBackroundColor = 0xE71C;

struct Border
{
	Insets<int> size;
	Insets<color_t> color;

	bool visible = true;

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

	Insets<int> margin;
	Insets<int> padding;

	Border border;

	color_t backgroundColor = Color::white;

	bool showBorder = true;
	bool showBackground = true;



protected:

	virtual void drawBackround(Canvas& canvas, int width, int height);
	virtual void drawBorder(Canvas& canvas, int width, int height);
	virtual void drawContent(Canvas& canvas, int width, int height);

	virtual void onMousePress(int x, int y, bool down);

	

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

class Window : public Widget
{
public:

	explicit Window()
	{
		showBackground = true;
		showBorder = true;

		backgroundColor = windowBackground;

		border.setColor(borderColorDark);
	}
};

class Button : public Widget
{
public:

	explicit Button(const TextStyle& textStyle)
		: textStyle(textStyle)
	{
		showBorder = true;
		showBackground = true;

		backgroundColor = buttonBackgroundColor;

		border.setColor(borderColorLight, borderColorDark);

		padding.left = 5;
		padding.right = 5;
		padding.top = 5;
		padding.bottom = 5;

		this->textStyle.color = Color::black;
		this->textStyle.outline = buttonBackgroundColor;
	}

	std::string caption;

protected:

	void drawContent(Canvas& canvas, int width, int height) override;
	void onMousePress(int x, int y, bool down) override;

private:

	TextStyle textStyle;

};

class GUIManager
{
public:

	explicit GUIManager();

	void addToScreen(int x, int y, Widget* widget);

	void mousePress(int x, int y, bool down);

	void update(Canvas& canvas);

private:

	Widget screen;
};

class Console
{
public:

	explicit Console(TextStyle style)
		: style(style), button(style)
	{
		window.setSize(600, 500);
		manager.addToScreen(300, 100, &window);

		button.setSize(100, 40);
		button.caption = "Test";

		window.addChild(100, 200, &button);
	}

	void input(const std::string& text);
	void backspace();
	void draw(Canvas& canvas);
	void mousePress(int x, int y, bool down)
	{
		manager.mousePress(x, y, down);
	}

private:

	const TextStyle style;

	std::string inputText;

	GUIManager manager;



	Window window;
	Button button;

};