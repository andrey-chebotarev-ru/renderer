#include "GuiManager.h"

#include <assert.h>
#include <algorithm>

#include "common/Debug.h"

GUIManager::GUIManager(const Font& font)
	: windowManager(*this), font(font)
{

}

void GUIManager::update(Canvas& canvas, int mouseX, int mouseY, bool debugMode)
{
	// Ограничим координаты курсора областью отрисовки
	mouseX = std::clamp(mouseX, 0, canvas.getWidth());
	mouseY = std::clamp(mouseY, 0, canvas.getHeight());

	Window* currentWindow = windowManager.getFocusWindow();

	if (mouseCapture.active) {
		switch (mouseCapture.target.type) {
		case GUIObjectType::Widget:
			break;
		case GUIObjectType::WindowHeader:
			updateWindowPos(mouseCapture.target.window, mouseX, mouseY);
			break;
		case GUIObjectType::WindowResize:
			updateWindowSize(mouseCapture.target.window, mouseCapture.target.resizeEdge, mouseX, mouseY);
			break;
		case GUIObjectType::Window:
		case GUIObjectType::None:
			break;
		}
	}
	
	windowManager.layout(canvas);
	trackMouse(mouseX, mouseY);
	windowManager.draw(canvas, debugMode);
}

void GUIManager::updateHover(const GUIObject& newObject)
{
	// Курсор все еще на том же объекте
	if (currentObject == newObject) {
		return;
	}

	/* Курсор переместился на другой объект */

	// Вызываем функцию смены курсора при изменении/сбросе грани
	if (setCursor && (currentObject.resizeEdge != newObject.resizeEdge) ) {
		setCursor(newObject.resizeEdge);
	}

	// Посылаем "старому" окну событие leave
	if (currentObject.window) {
		currentObject.window->onMouseLeave(currentObject);
	}

	// Уведомляем "старый" виджет
	if (currentObject.widget) {
		currentObject.widget->onMouseLeave();
	}

	// Обновляем текущий объект
	currentObject = newObject;

	// И посылаем события виджету и окну
	if (currentObject.window) {
		currentObject.window->onMouseEnter(currentObject);
	}

	if (currentObject.widget) {
		currentObject.widget->onMouseEnter();
	}
}

void GUIManager::trackMouse(int x, int y)
{
	GUIObject target;

	if (mouseCapture.active) {
		GUIObject hover = windowManager.hoverTest(x, y);

		if (hover == mouseCapture.target) {
			target = hover;
		}
	}
	else {
		Window* currentWindow = windowManager.getFocusWindow();

		if (currentWindow != nullptr) {
			target = currentWindow->findObject(x, y);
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

	Rect2i rect = mouseCapture.initialRect;

	rect.x += x - mouseCapture.startX;
	rect.y += y - mouseCapture.startY;

	window->setAbsoluteRect(rect);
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

	const int minWidth = window->getMinWidth();
	const int minHeight = window->getMinHeight();

	const int dx = x - mouseCapture.startX;
	const int dy = y - mouseCapture.startY;

	const Rect2i initial = mouseCapture.initialRect;
	Rect2i rect = initial;

	if (edge & ResizeEdge::Left) {
		rect.w = std::max(minWidth, initial.w - dx);
		rect.x = initial.x + initial.w - rect.w;
	}

	if (edge & ResizeEdge::Right) {
		rect.w = std::max(minWidth, initial.w + dx);
	}

	if (edge & ResizeEdge::Top) {
		rect.h = std::max(minHeight, initial.h - dy);
		rect.y = initial.y + initial.h - rect.h;
	}

	if (edge & ResizeEdge::Bottom) {
		rect.h = std::max(minHeight, initial.h + dy);
	}

	if (window->getAbsoluteRect() != rect) {
		window->setAbsoluteRect(rect);
		window->onResize();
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

		GUIObject hit = windowManager.hoverTest(x, y);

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
		case GUIObjectType::Widget:
			captureWidget(hit.widget, x, y);
			break;
		case GUIObjectType::WindowHeader:
			beginWindowDrag(hit.window, x, y);
			break;
		case GUIObjectType::None:
			windowManager.removeFocus();
			break;
		case GUIObjectType::WindowResize:
			beginWindowResize(hit.window, hit.resizeEdge, x, y);
			break;
		case GUIObjectType::Window:
			break;
		}

		// Обновляем фокус (нужно упростить код)
		GUIObject focus = windowManager.getFocus();

		if (hit != focus) {

			if (focus.widget) {
				focus.widget->onRemoveFocus();
			}

			if (hit.widget) {
				hit.widget->onSetFocus();
			}

			windowManager.setFocus(hit);

		}
	}
	else {

		if (!mouseCapture.active) {
			return;
		}

		GUIObject& hit = mouseCapture.target;

		switch (mouseCapture.target.type) {
		case GUIObjectType::Widget:
			uncaptureWidget(hit.widget, x, y);
			break;
		case GUIObjectType::WindowHeader:
			endWindowDrag(x, y);
			break;
		case GUIObjectType::WindowResize:
			endWindowResize(x, y);
			break;
		case GUIObjectType::Window:
			break;
		case GUIObjectType::None:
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

void GUIManager::textInput(const std::string& text)
{
	Widget* widget = windowManager.getFocusWidget();

	if (widget) {
		for (unsigned char ch : text) {
			if (ch >= 32 && ch <= 126) {
				widget->onTextInput(static_cast<uint8_t>(ch));
			}
		}
	}
}

void GUIManager::keyDown(Key key)
{
	Widget* widget = windowManager.getFocusWidget();

	if (widget) {
		widget->onKeyDown(key);
	}
}