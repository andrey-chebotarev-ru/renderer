#include "GuiManager.h"
#include "common/Debug.h"

GUIManager::GUIManager(const Font& font)
	: font(font)
{

}

void GUIManager::update(Canvas& canvas, int mouseX, int mouseY)
{
	Rect2i screenRect = canvas.getVieport();

	for (auto& window : windows) {
		window.get()->layout(screenRect);
	}

	Widget* w = capturedWidget.widget;

	if (w != nullptr) {

		if (w->getType() == WidgetType::WindowHeader && currentWindow != nullptr)
		{
			currentWindow->setPos(mouseX - capturedWidget.offsetX, mouseY - capturedWidget.offsetY);
		}
		else {
			if (w->checkPoint(mouseX, mouseY)) {
				// Посылаем событие и меняем состояние
				if (capturedWidget.state == CapturedWidget::State::UP) {
					w->onMouseButtonDown(mouseX, mouseY);
					capturedWidget.state = CapturedWidget::State::DOWN;
				}
			}
			else {
				// Посылаем событие и меняем состояние
				if (capturedWidget.state == CapturedWidget::State::DOWN) {
					w->onMouseButtonUp(mouseX, mouseY);
					capturedWidget.state = CapturedWidget::State::UP;
				}
			}
		}
		
	}

	for (auto& window : windows) {
		window.get()->draw(canvas);
	}
}

// Пока без излишеств
void GUIManager::mouseEvent(int x, int y, bool down)
{
	if (currentWindow == nullptr) {
		return;
	}

	if (down) {
		// При нажатии фиксируем виджет и посылаем ему событие нажатия
		Widget* w = currentWindow->get(x, y);

		if (w != nullptr) {
			w->onMouseButtonDown(x, y);

			capturedWidget.widget = w;
			capturedWidget.state = CapturedWidget::State::DOWN;

			Rect2i rect = currentWindow->getRect();

			capturedWidget.offsetX = x - rect.x;
			capturedWidget.offsetY = y - rect.y;
		}
	}
	else {
		// При отпускании проверяем факт нахождения курсора в границах виджета и посылаем ему событие отпускания кнопки и клик
		Widget* w = capturedWidget.widget;

		if (w != nullptr) {

			if (capturedWidget.state == CapturedWidget::State::DOWN) {
				w->onMouseButtonUp(x, y);
				capturedWidget.state = CapturedWidget::State::UP;
			}
		
			if (w->checkPoint(x, y) && w->onClick) {
				w->onClick();
			}

			capturedWidget.widget = nullptr;

			capturedWidget.offsetX = 0;
			capturedWidget.offsetY = 0;
		}
	}
}