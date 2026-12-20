#include "GuiManager.h"
#include "common/Debug.h"

GUIManager::GUIManager()
{
	screen.showBorder = false;
	screen.showBackground = false;
}

void GUIManager::addToScreen(int x, int y, Widget* widget)
{
	screen.addChild(x, y, widget);
}

void GUIManager::update(Canvas& canvas, int mouseX, int mouseY)
{
	Rect2i screenRect = canvas.getVieport();

	screen.setRect(screenRect);
	screen.layout(screenRect, screenRect);

	Widget* w = selectedWidget.widget;

	if (w != nullptr) {

		if (w->checkPoint(mouseX, mouseY)) {
			// Посылаем событие и меняем состояние
			if (selectedWidget.state == SelectedWidget::State::UP) {
				w->onMouseButtonDown(mouseX, mouseY);
				selectedWidget.state = SelectedWidget::State::DOWN;
			}
		}
		else {
			// Посылаем событие и меняем состояние
			if (selectedWidget.state == SelectedWidget::State::DOWN) {
				w->onMouseButtonUp(mouseX, mouseY);
				selectedWidget.state = SelectedWidget::State::UP;
			}
		}
	}

	screen.draw(canvas);
}

// Пока без излишеств
void GUIManager::mouseEvent(int x, int y, bool down)
{
	
	if (down) {
		// При нажатии фиксируем виджет и посылаем ему событие нажатия
		Widget* w = screen.get(x, y);

		if (w != nullptr) {
			w->onMouseButtonDown(x, y);

			selectedWidget.widget = w;
			selectedWidget.state = SelectedWidget::State::DOWN;
		}
	}
	else {
		// При отпускании проверяем факт нахождения курсора в границах виджета и посылаем ему событие отпускания кнопки и клик
		Widget* w = selectedWidget.widget;

		if (w != nullptr) {

			if (selectedWidget.state == SelectedWidget::State::DOWN) {
				w->onMouseButtonUp(x, y);
				selectedWidget.state = SelectedWidget::State::UP;
			}
		
			if (w->checkPoint(x, y) && w->onClick) {
				w->onClick();
			}

			selectedWidget.widget = nullptr;
		}
	}
}