#include "Window.h"

WindowHeader::WindowHeader(const Font& font)
	: font(font), Widget(WidgetType::WindowHeader)
{
	showBackground = false;
}

void WindowHeader::drawContent(Canvas& canvas, int width, int height)
{
	color_t startColor = (active ? 0x198C : 0x528A);
	color_t endColor = (active ? 0x64DB : 0xAD55);

	canvas.drawGradientRect(Rect2i(0, 0, width, height), startColor, endColor, GradientDirection::Horizontal);

	TextStyle textStyle = {
		.font = font,
		.color = Color::white,
		.outline = Color::black
	};

	canvas.drawText(title, 5, height / 2 - font.charHeight / 2, textStyle);
}

WindowContent::WindowContent()
{
	showBackground = true;
	backgroundColor = windowBackground;
}

constexpr int headerHeight = 30;

WindowRoot::WindowRoot(int width, int height)
{
	showBackground = false;

	setSize(width, height);

	border.setColor(borderColorDark);
	border.setSize(1);
}

Window::Window(int width, int height, const Font& font)
	: header(font), root(width, height)
{
	header.setSize(width, headerHeight);

	root.addChild(0, 0, &header);

	content.setSize(width , height - headerHeight);
	
	root.addChild(0, headerHeight, &content);
}

void Window::layout(const Rect2i& screenRect)
{
	root.layout(screenRect, screenRect);
}

void Window::draw(Canvas& canvas)
{
	root.draw(canvas);
}

Widget* Window::get(int x, int y)
{
	return root.get(x, y);
}

void Window::addWidget(int x, int y, Widget* widget)
{
	content.addChild(x, y, widget);
}