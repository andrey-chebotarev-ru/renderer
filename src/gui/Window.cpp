#include "Window.h"

#include <algorithm>

#include "common/Debug.h"

#include "GuiManager.h"
#include "WindowManager.h"

void WindowHeader::init(const std::string& title)
{
	this->title = title;

	showBackground = true;

	padding.set(5, 0);
}

void WindowHeader::drawBackground(Canvas& canvas, int width, int height)
{
	color_t startColor = (active ? 0x198C : 0x528A);
	color_t endColor = (active ? 0x64DB : 0xAD55);

	canvas.drawGradientRect(Rect2i(0, 0, width, height), startColor, endColor, GradientDirection::Horizontal);
}

void WindowHeader::drawContent(Canvas& canvas, int width, int height)
{
	TextStyle textStyle = {
		.font = font,
		.color = Color::white,
		.outline = Color::black
	};

	canvas.drawText(title, 0, height / 2 - font.charHeight / 2, textStyle);
}

void WindowContent::init(int dummy)
{
	showBackground = true;
	backgroundColor = windowBackground;

	padding.set(10);
}

constexpr int headerHeight = 30;

void WindowRoot::init(int dummy)
{
	showBackground = false;

	border.setColor(borderColorDark);
	border.setSize(1);
}

Window::Window(WindowManager& windowManager, const Rect2i& rect, const std::string& title, const Font& font)
	: windowManager(windowManager), font(font)
{
	closeButton = createButton(
		Rect2i(0, 0, 20, 20), "x"
	);

	closeButton->onClick = [&]()
		{
			this->close();
		};

	root = createWidget<WindowRoot>(
		rect,
		WidgetType::Default,
		0
	);

	header = createWidget<WindowHeader>(
		Rect2i(0, 0, rect.w, headerHeight),
		WidgetType::WindowHeader,
		title
	);

	content = createWidget<WindowContent>(
		Rect2i(0, 0, rect.w, rect.h - headerHeight),
		WidgetType::WindowContent,
		0
	);

	header->setSize(rect.w, headerHeight);

	root->addChild(0, 0, header);
	root->addChild(0, headerHeight, content);

	header->addChild(0, 0, closeButton, HAlignment::Right, VAlignment::Center);

	layout();
}

void Window::init()
{

}

Rect2i Window::getScreenRect() const
{
	return windowManager.getScreenRect();
}

void Window::layout()
{
	root->layout();
}

void Window::draw(Canvas& canvas)
{
	root->draw(canvas);
}

Widget* Window::hitTest(int x, int y)
{
	return root->hitTest(x, y);
}

void Window::addWidget(int x, int y, Widget* widget, HAlignment hAlign, VAlignment vAlign)
{
	content->addChild(x, y, widget, hAlign, vAlign);
}

bool Window::close()
{
	return windowManager.closeWindow(this);
}

void Window::onShow()
{

}

void Window::onHide()
{

}

void Window::onClose()
{

}

bool Window::onResize(const Rect2i& rect, uint8_t edge)
{
	if (rect.w < 150 || rect.h < 150) {
		return false;
	}

	header->setSize(rect.w, headerHeight);
	content->setSize(rect.w, rect.h - headerHeight);

	layout(); // Изменидись размеры ключевых виджетов

	closeButton->setPos(0, 0, HAlignment::Right, VAlignment::Center);
	
	if (updateLayout) {
		updateLayout();
	}

	return true;
}