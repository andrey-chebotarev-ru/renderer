#include "Window.h"

#include <algorithm>

#include "common/Debug.h"

#include "GuiManager.h"
#include "WindowManager.h"

void WindowHeader::init()
{
	showBackground = true;

	setWidthMode(SizeMode::Fill);
	setHeightMode(SizeMode::Fixed);
	setHeight(headerHeight);

	titleLabel = window.createLabel();

	titleLabel->setAlign(HAlignment::Left, VAlignment::Center);

	titleLabel->setTextColor(Color::white);
	titleLabel->setTextOutlineColor(Color::black);
	titleLabel->setTextOutlineEnabled(true);

	titleLabel->mouseTransparent = true;

	closeButton = window.createButton("x");

	closeButton->setAlign(HAlignment::Right, VAlignment::Center);

	closeButton->onClick = [&]()
		{
			window.close();
		};

	Cell* titleCell = window.createCell(titleLabel);
	
	titleCell->setWeight(0);
	titleCell->mouseTransparent = true;

	Cell* controlCell = window.createCell(closeButton);

	controlCell->setWeight(1);
	controlCell->mouseTransparent = true;

	setWidthMode(SizeMode::Fill);
	setHeightMode(SizeMode::Fill);

	mouseTransparent = true;
	
	addCell(titleCell);
	addCell(controlCell);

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

	setWidthMode(SizeMode::Fill);
	setHeightMode(SizeMode::Fill);

	padding.set(10);
}


/*
void WindowRoot::init(WindowContent* content, WindowHeader* header)
{
	this->content = content;
	this->header = header;

	showBackground = false;

	border.setColor(borderColorDark);
	border.setSize(1);
}
*/

void WindowRoot::init()
{
	showBackground = false;

	border.setColor(borderColorDark);
	border.setSize(1);
}

/*
Size2i WindowRoot::measureContent()
{
	header->measure();
	content->measure();

	int width = std::max(content->measuredSize.w, header->measuredSize.w);
	int height = content->measuredSize.h + header->measuredSize.h;

	return { width, height };
}
*/

Window::Window(WindowManager& windowManager, const Font& font)
	: windowManager(windowManager), font(font)
{
	header = createWidget<WindowHeader>();

	content = createWidget<WindowContent>();

	root = createWidget<WindowRoot>();

	//content->widthMode = SizeMode::Fill;
	//content->heightMode = SizeMode::Fill;
	//content->setPos(0, headerHeight);

	//header->widthMode = SizeMode::Fill;
	//header->heightMode = SizeMode::Fixed;
	//header->setPos(0, 0);
	//header->setHeight(headerHeight);
	
	headerCell = createCell(header);
	
	contentCell = createCell(content);
	
	contentCell->setWeight(1.0f);

	root->addCell(headerCell);
	root->addCell(contentCell);

}

void Window::init()
{
	
}

void Window::adjustSize()
{
	root->widthMode = SizeMode::Auto;
	root->heightMode = SizeMode::Auto;

	root->measure();

	const Size2i size = root->getMeasuredSize();

	setSize(size);

	minWidth = size.w;
	minHeight = size.h;

	root->widthMode = SizeMode::Fixed;
	root->heightMode = SizeMode::Fixed;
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

		// Определяем попал ли курсов в область изменения размера окна
		if (resizable) {
			result.resizeEdge = findResizeAreas(windowRect, x, y);
		}
		
		if (result.resizeEdge != ResizeEdge::None) {
			result.type = GUIObjectType::WindowResize;
		}
		else
		{
			result.widget = findWidget(x, y);

			// Курсор в области заголовка, пустой области окна или навден на какой-то виджет
			if (result.widget == headerCell) {
				result.type = GUIObjectType::WindowHeader;
			}
			else if (result.widget == content) {
				result.type = GUIObjectType::Window;
			}
			else {
				result.type = GUIObjectType::Widget;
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