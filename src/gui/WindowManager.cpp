#include "WindowManager.h"

#include <assert.h>

HitTestResult WindowManager::hitTest(int x, int y) const
{
	const Window* topWindow = getTopWindow();

	HitTestResult result{};

	// Возвращаем результат по-умолчанию если список окон пуст
	if (topWindow == nullptr) {
		return result;
	}

	// Проверяем окна от ближних к дальним
	for (auto window : visibleWindows) {

		Rect2i windowRect = window->getLocalRect();

		if (windowRect.pointInside(x, y)) {

			result.window = window;

			Widget* widget = window->hitTest(x, y);
			
			if (widget == nullptr) {
				result.type = HitType::Window;
			}
			else {
				Rect2i widgetRect = widget->getRect();

				result.widget = widget;

				if (widget->getType() == WidgetType::WindowHeader) {
					result.type = HitType::WindowHeader;
				}
				else {
					result.type = HitType::Widget;
				}
			}

			// Досрочно завершаем цикл и возвращаем результат
			return result;
		}
	}

	return result;
}

int WindowManager::getWindowIdx(const Window* window)
{
	// Нужно перебрать и сравнить указатели
	for (int idx = 0; idx < visibleWindows.size(); idx++) {

		if (visibleWindows[idx] == window) {
			return idx;
		}
	}

	return invalidWindowIdx;
}

Window* WindowManager::getTopWindow() const
{
	// В списке нет ни одного окна
	if (visibleWindows.size() == 0) {
		return nullptr;
	}

	return visibleWindows.front();
}

Window* WindowManager::getCurrentWindow() const
{
	return currentWindow;
}

/*
* Установка фокуса на определенное окно
* При передаче nullptr фокус снимается с текущего окна
*/
void WindowManager::setFocus(Window* window)
{
	assert(window);

	int idx = getWindowIdx(window);

	// Окно не найдено
	if (idx == invalidWindowIdx) {
		return;
	}

	// Текущее окно уже в фокусе
	if (window == getCurrentWindow()) {
		window->setActive(true);
		return;
	}

	// Деактивируем старое окно
	if (currentWindow != nullptr) {
		currentWindow->setActive(false);
	}

	// И активируем найденное
	window->setActive(true);

	// Переставляем найденное окно в начало списка для корректной отрисовки
	std::rotate(visibleWindows.begin(), visibleWindows.begin() + idx, visibleWindows.begin() + idx + 1);

	// Обновляем указатель на окно в фокусе
	currentWindow = window;
}

void WindowManager::removeFocus()
{
	if (currentWindow != nullptr) {
		currentWindow->setActive(false);
		currentWindow = nullptr;
	}
}

void WindowManager::layout(Canvas& canvas)
{
	Rect2i screenRect = canvas.getViewport();

	for (auto& window : visibleWindows) {
		window->layout(screenRect);
	}
}

void WindowManager::draw(Canvas& canvas)
{
	// Рисуем окна от дальних к ближним
	for (auto iter = visibleWindows.rbegin(); iter != visibleWindows.rend(); iter++) {
		(*iter)->draw(canvas);
	}
}

bool WindowManager::showWindow(Window* window)
{
	bool added = false;
	auto iter = std::find(visibleWindows.begin(), visibleWindows.end(), window);

	// Окно нет в списке видимых - добавляем его в начало для облегчения установки фокуса
	if (iter == visibleWindows.end()) {
		visibleWindows.insert(visibleWindows.begin(), window);
		added = true;
	}

	setFocus(window);

	return added;
}

bool WindowManager::hideWindow(Window* window)
{
	bool removed = false;
	auto iter = std::find(visibleWindows.begin(), visibleWindows.end(), window);

	// Окна есть в списке видимых - удаляем его из него
	if (iter != visibleWindows.end()) {
		std::erase(visibleWindows, window);
		removed = true;
	}

	// Если скрываем текущее окно - убираем фокус
	if (window == currentWindow) {
		removeFocus();
	}

	return removed;
}