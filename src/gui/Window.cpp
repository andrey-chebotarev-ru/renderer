#include "Window.h"

WindowHeader::WindowHeader(const TextStyle& textStyle)
	: textStyle(textStyle)
{
	showBackground = true;
	backgroundColor = Color::blue;

	showBorder = false;

	this->textStyle.color = Color::white;
	this->textStyle.outline = Color::black;
}

void WindowHeader::setTitle(const std::string& title)
{
	this->title = title;
}

void WindowHeader::drawContent(Canvas& canvas, int width, int height)
{
	canvas.drawText(title, 5, height / 2 - textStyle.font.charHeight / 2, textStyle);
}

WindowContent::WindowContent()
{
	showBackground = true;
	backgroundColor = windowBackground;

	showBorder = false;
}

constexpr int headerHeight = 30;

Window::Window(int width, int height, const TextStyle& textStyle)
	: header(textStyle)
{
	showBackground = false;
	showBorder = true;

	setSize(width, height);

	border.setColor(borderColorDark);

	header.setSize(width - 2, headerHeight);

	addChild(1, 1, &header);

	content.setSize(width - 2, height - headerHeight - 1);
	
	addChild(1, headerHeight, &content);
}

void Window::setTitle(const std::string& title)
{
	header.setTitle(title);
}

void Window::addWidget(int x, int y, Widget* widget)
{
	content.addChild(x, y, widget);
}