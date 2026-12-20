#pragma once

#include "Widget.h"

class WindowHeader : public Widget
{
public:

	explicit WindowHeader(const TextStyle& textStyle);

	void setTitle(const std::string& title);

protected:

	void drawContent(Canvas& canvas, int width, int height) override;

private:

	std::string title;
	TextStyle textStyle;
};

class WindowContent : public Widget
{
public:

	explicit WindowContent();
};

class Window : public Widget
{
public:

	explicit Window(int width, int height, const TextStyle& textStyle);

	void setTitle(const std::string& title);
	
	void addWidget(int x, int y, Widget* widget);

private:

	WindowHeader header;
	WindowContent content;
};
