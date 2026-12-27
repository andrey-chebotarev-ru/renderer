#include "Window.h"

#include <algorithm>

#include "common/Debug.h"

#include "GuiManager.h"
#include "WindowManager.h"

void WindowHeader::init()
{
	showBackground = true;

	titleLabel = window.createLabel(
		Rect2i(0, 0, 10, 10),
		window.getTitle()
	);

	titleLabel->setAlign(HAlignment::Left, VAlignment::Center);

	TextStyle textStyle = {
		.color = Color::white,
		.outline = Color::black,
		.drawOutline = true
	};

	titleLabel->setTextStyle(textStyle);

	addChild(titleLabel);

	padding.set(5, 0);
}

void WindowHeader::drawBackground(Canvas& canvas, int width, int height)
{
	color_t startColor = (window.isActive() ? 0x198C : 0x528A);
	color_t endColor = (window.isActive() ? 0x64DB : 0xAD55);

	canvas.drawGradientRect(Rect2i(0, 0, width, height), startColor, endColor, GradientDirection::Horizontal);
}

void WindowHeader::drawContent(Canvas& canvas, int width, int height)
{
}

void WindowContent::init()
{
	showBackground = true;
	backgroundColor = windowBackground;

	padding.set(10);
}

constexpr int headerHeight = 30;

void WindowRoot::init()
{
	showBackground = false;

	border.setColor(borderColorDark);
	border.setSize(1);
}

Window::Window(WindowManager& windowManager, const Rect2i& rect, const std::string& title, const Font& font)
	: windowManager(windowManager), font(font)
{
	setTitle(title);

	closeButton = createButton(
		Rect2i(0, 0, 20, 20), "x"
	);

	closeButton->setAlign(HAlignment::Right, VAlignment::Center);

	closeButton->onClick = [&]()
		{
			this->close();
		};

	root = createWidget<WindowRoot>(
		rect,
		WidgetType::Default
	);

	header = createWidget<WindowHeader>(
		Rect2i(0, 0, rect.w, headerHeight),
		WidgetType::WindowHeader
	);

	content = createWidget<WindowContent>(
		Rect2i(0, headerHeight, rect.w, rect.h - headerHeight),
		WidgetType::WindowContent
	);

	content->widthMode = SizeMode::Fill;
	content->heightMode = SizeMode::Fill;

	header->widthMode = SizeMode::Fill;
	header->heightMode = SizeMode::Fixed;
	header->setSize(rect.w, headerHeight);

	root->widthMode = SizeMode::Fixed;
	root->heightMode = SizeMode::Fixed;
	root->addChild(header);
	root->addChild(content);

	header->addChild(closeButton);
}

void Window::init()
{
	layout();

	minWidth = root->measuredSize.w;
	minHeight = root->measuredSize.h;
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

Widget* Window::findWidget(int x, int y)
{
	return root->find(x, y);
}

uint8_t Window::findResizeAreas(const Rect2i& windowRect, int x, int y)
{
	constexpr int areaSize = 5;

	uint8_t result = ResizeEdge::None;

	Rect2i leftResizeArea, rightResizeArea, topResizeArea, bottomResizeArea;

	leftResizeArea.x = windowRect.x;
	leftResizeArea.y = windowRect.y;
	leftResizeArea.w = areaSize;
	leftResizeArea.h = windowRect.h;

	rightResizeArea.x = (windowRect.x + windowRect.w) - areaSize;
	rightResizeArea.y = windowRect.y;
	rightResizeArea.w = areaSize;
	rightResizeArea.h = windowRect.h;

	topResizeArea.x = windowRect.x;
	topResizeArea.y = windowRect.y;
	topResizeArea.w = windowRect.w;
	topResizeArea.h = areaSize;

	bottomResizeArea.x = windowRect.x;
	bottomResizeArea.y = (windowRect.y + windowRect.h) - areaSize;
	bottomResizeArea.w = windowRect.w;
	bottomResizeArea.h = areaSize;

	if (leftResizeArea.pointInside(x, y)) {
		result |= ResizeEdge::Left;
	}

	if (rightResizeArea.pointInside(x, y)) {
		result |= ResizeEdge::Right;
	}

	if (topResizeArea.pointInside(x, y)) {
		result |= ResizeEdge::Top;
	}

	if (bottomResizeArea.pointInside(x, y)) {
		result |= ResizeEdge::Bottom;
	}

	return result;
}

GUIObject Window::findObject(int x, int y)
{
	GUIObject result;
	Rect2i windowRect = getAbsoluteRect();

	if (windowRect.pointInside(x, y)) {

		result.window = this;

		if (resizable) {
			result.resizeEdge = findResizeAreas(windowRect, x, y);
		}
		
		if (result.resizeEdge != ResizeEdge::None) {
			result.type = GUIObjectType::WindowResize;
		}
		else {
			Widget* widget = findWidget(x, y);

			if (widget == nullptr) {
				result.type = GUIObjectType::Window;
			}
			else {
				Rect2i widgetRect = widget->getAbsoluteRect();

				result.widget = widget;

				if (widget->getType() == WidgetType::WindowHeader) {
					result.type = GUIObjectType::WindowHeader;
				}
				else if (widget->getType() == WidgetType::WindowContent) {

					if (result.resizeEdge != ResizeEdge::None) {
						result.type = GUIObjectType::WindowResize;
					}
					else {
						result.type = GUIObjectType::Window;
					}
				}
				else {
					result.type = GUIObjectType::Widget;
				}
			}
		}
	}

	return result;
}

void Window::addWidget(Widget* widget)
{
	content->addChild(widget);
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

void Window::onResize()
{

}

void Window::onMouseEnter(GUIObject object)
{
	if (object.type == GUIObjectType::WindowResize) {
		//Debug::printf("Enter: {}", object.getEdgeName());
	}
}

void Window::onMouseLeave(GUIObject object)
{
	if (object.type == GUIObjectType::WindowResize) {
		//Debug::printf("Leave: {}", object.getEdgeName());
	}
}