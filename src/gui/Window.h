#pragma once

#include "Widget.h"

class WindowHeader : public Widget
{
public:

	explicit WindowHeader(const Font& font);
	
	bool active = true;
	std::string title = "";

protected:

	void drawContent(Canvas& canvas, int width, int height) override;

private:

	const Font& font;
};

class WindowContent : public Widget
{
public:

	explicit WindowContent();
};

class WindowRoot : public Widget
{
public:

	explicit WindowRoot(int width, int height);
};

class Window
{
public:

	explicit Window(int width, int height, const Font& font);

	virtual ~Window() = default;

	void setTitle(const std::string& title) {
		header.title = title;
	}

	void setActive(bool active) {
		header.active = active;
	}

	void setPos(int x, int y) {
		root.setPos(x, y);
	}

	std::string getTitle() {
		return header.title;
	}

	Rect2i getRect() {
		return root.getRect();
	}

	void layout(const Rect2i& screenRect);
	void draw(Canvas& canvas);

	Widget* get(int x, int y);

	void addWidget(int x, int y, Widget* widget);

private:

	WindowRoot root;

	WindowHeader header;
	WindowContent content;
};