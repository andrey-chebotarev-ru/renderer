#include "GuiManager.h"

#include <assert.h>
#include <algorithm>

#include "common/Debug.h"

GUIManager::GUIManager(const Font& font)
	: windowManager(*this), font(font)
{

}

void GUIManager::update(Canvas& canvas, int mouseX, int mouseY)
{
	// Ограничим координаты курсора областью отрисовки
	mouseX = std::clamp(mouseX, 0, canvas.getWidth());
	mouseY = std::clamp(mouseY, 0, canvas.getHeight());

	Window* currentWindow = windowManager.getCurrentWindow();

	if (mouseCapture.active) {
		switch (mouseCapture.target.type) {
		case HitType::Widget:
			break;
		case HitType::WindowHeader:
			updateWindowPos(mouseCapture.target.window, mouseX, mouseY);
			break;
		case HitType::WindowResize:
			updateWindowSize(mouseCapture.target.window, mouseCapture.target.resizeEdge, mouseX, mouseY);
			break;
		case HitType::Window:
		case HitType::None:
			break;
		}
	}
	
	windowManager.layout(canvas);
	trackMouse(mouseX, mouseY);
	windowManager.draw(canvas);
}

void GUIManager::updateHover(Widget* widget)
{
	// Курсор все еще на том же виджете
	if (hoveredWidget == widget) {
		return;
	}

	// Курсор переместился на другой виджет - посылаем текущему виджету событие
	if (hoveredWidget != nullptr) {
		hoveredWidget->onMouseLeave();
	}

	// Обновляем указатель
	hoveredWidget = widget;

	// И посылаем событие новому виджету
	if (hoveredWidget != nullptr) {
		hoveredWidget->onMouseEnter();
	}
}

void GUIManager::trackMouse(int x, int y)
{
	Widget* target = nullptr;

	if (mouseCapture.active) {
		Widget* w = mouseCapture.target.widget;

		if (w && w->pointInside(x, y)) {
			target = w;
		}
		
	}
	else {
		Window* currentWindow = windowManager.getCurrentWindow();

		if (currentWindow != nullptr) {
			target = currentWindow->hitTest(x, y);
			
		}
	}

	updateHover(target);		
}

void GUIManager::captureWidget(Widget* widget, int x, int y)
{
	assert(widget);

	widget->onMouseButtonDown(x, y);
}

void GUIManager::uncaptureWidget(Widget* widget, int x, int y)
{
	assert(widget);

	widget->onMouseButtonUp(x, y);
}

void GUIManager::beginWindowDrag(Window* window, int x, int y)
{
	mouseCapture.initialRect = window->getAbsoluteRect();
}

void GUIManager::updateWindowPos(Window* window, int x, int y)
{
	assert(window);

	const int dx = x - mouseCapture.startX;
	const int dy = y - mouseCapture.startY;

	const int posX = mouseCapture.initialRect.x + dx;
	const int posY = mouseCapture.initialRect.y + dy;

	window->setPos(posX, posY);
}

void GUIManager::endWindowDrag(int x, int y)
{

}

void GUIManager::beginWindowResize(Window* window, uint8_t edge,  int x, int y)
{
	mouseCapture.initialRect = window->getAbsoluteRect();
}

void GUIManager::updateWindowSize(Window* window, uint8_t edge, int x, int y)
{
	assert(window);

	const int dx = x - mouseCapture.startX;
	const int dy = y - mouseCapture.startY;

	Rect2i rect = mouseCapture.initialRect;

	if (edge & ResizeEdge::Left) {
		rect.x = mouseCapture.initialRect.x + dx;
		rect.w = mouseCapture.initialRect.w - dx;
	}

	if (edge & ResizeEdge::Right) {
		rect.w = mouseCapture.initialRect.w + dx;
	}

	if (edge & ResizeEdge::Top) {
		rect.y = mouseCapture.initialRect.y + dy;
		rect.h = mouseCapture.initialRect.h - dy;
	}

	if (edge & ResizeEdge::Bottom) {
		rect.h = mouseCapture.initialRect.h + dy;
	}

	if (window->getLocalRect() != rect) {

		if (window->onResize(rect, edge)) {
			
			window->setRect(rect);
			window->layout();
		}
	}
}

void GUIManager::endWindowResize(int x, int y)
{

}

// Пока без излишеств
void GUIManager::mouseEvent(int x, int y, bool down)
{
	if (down) {
		
		if (mouseCapture.active) {
			return;
		}

		HitTestResult hit = windowManager.hitTest(x, y);

		if (hit.window) {
			windowManager.setFocus(hit.window);
		}

		mouseCapture.target = hit;
		mouseCapture.startX = x;
		mouseCapture.startY = y;
		mouseCapture.active = true;

		trackMouse(x, y);
		std::string edges;

		switch (hit.type) {
		case HitType::Widget:
			captureWidget(hit.widget, x, y);
			break;
		case HitType::WindowHeader:
			beginWindowDrag(hit.window, x, y);
			break;
		case HitType::None:
			windowManager.removeFocus();
			break;
		case HitType::WindowResize:
			beginWindowResize(hit.window, hit.resizeEdge, x, y);

			if (hit.resizeEdge & ResizeEdge::Left) {
				edges += " Left";
			}
			if (hit.resizeEdge & ResizeEdge::Right) {
				edges += " Right";
			}
			if (hit.resizeEdge & ResizeEdge::Top) {
				edges += " Top";
			}
			if (hit.resizeEdge & ResizeEdge::Bottom) {
				edges += " Bottom";
			}
			Debug::printf("Hit resize: {}", edges);
			break;
		case HitType::Window:
			Debug::print("Hit window");
			break;
		}
	}
	else {

		if (!mouseCapture.active) {
			return;
		}

		HitTestResult& hit = mouseCapture.target;

		switch (mouseCapture.target.type) {
		case HitType::Widget:
			uncaptureWidget(hit.widget, x, y);
			break;
		case HitType::WindowHeader:
			endWindowDrag(x, y);
			break;
		case HitType::WindowResize:
			endWindowResize(x, y);
			break;
		case HitType::Window:
			break;
		case HitType::None:
			break;
		}

		mouseCapture = {};

		trackMouse(x, y);
	}
}

bool GUIManager::showWindow(Window* window)
{
	assert(window);

	if (windowManager.showWindow(window)) {
		window->onShow();
		return true;
	}

	return false;
}

bool GUIManager::hideWindow(Window* window)
{
	if (windowManager.hideWindow(window)) {
		window->onHide();

		if (mouseCapture.target.window == window) {
			mouseCapture.active = false;
		}

		return true;
	}

	return false;
}

bool GUIManager::closeWindow(Window* window)
{
	if (hideWindow(window)) {
		window->onClose();
		return true;
	}

	return false;
}

void GUIManager::setFocus(Window* window)
{
	assert(window);

	windowManager.setFocus(window);
}