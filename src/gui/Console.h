#pragma once

#include "common/Timer.h"

#include "renderer/Canvas.h"

class Console
{
public:

	explicit Console(TextStyle style)
		: style(style) {
	}

	void input(const std::string& text);
	void backspace();
	void draw(Canvas& canvas);

private:

	const TextStyle style;

	std::string inputText;
};

struct Insets
{
	int left = 0;
	int right = 0;
	int top = 0;
	int bottom = 0;
};

class Widget
{
public:

	explicit Widget() = default;

	void layout(Rect2i parentRect, Rect2i parentViewport);
	
	void draw(Canvas canvas);

	void addChild(Widget* widget);

	Insets padding;

private:

	Rect2i localRect;

	Rect2i absoluteRect;
	Rect2i contentRect;
	Rect2i viewport;

	Widget* parent = nullptr;

	bool contentVisible = true;

	std::vector<Widget*> children;

	virtual void drawContent(Canvas& canvas);
};

class GUIManager
{
public:

	explicit GUIManager(Canvas& canvas);

	void update();

private:

	Canvas& canvas;
};