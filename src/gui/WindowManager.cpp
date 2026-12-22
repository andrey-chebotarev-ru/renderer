#include "WindowManager.h"

Window* WindowManager::activate(int x, int y)
{
	// Нет окон - не даем указателю topWindow ссылаться на несуществующий элемент 
	if (windows.size() == 0) {
		return nullptr;
	}

	Window* topWindow = windows[topWindowIdx].get();

	for (int idx = 0; idx < windows.size(); idx++) {

		Window* window = windows[idx].get();
		Rect2i rect = window->getRect();

		// Проверяем окна от ближних к дальним
		if (x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h) {

			setFocus(window);
			
			// Досрочно завершаем цикл и возвращаем результат
			return window;
		}
	}

	// Обрабатываем нажатие на область вне окон деактивируя окно в фокусе (оно может быть уже не в фокусе по факту)
	topWindow->setActive(false);
	return nullptr;
}

void WindowManager::setFocus(Window* window)
{
	// Нет окон - не даем указателю topWindow ссылаться на несуществующий элемент 
	if (windows.size() == 0) {
		return;
	}

	Window* topWindow = windows[topWindowIdx].get();

	// Нужно перебрать и сравнить указатели
	for (int idx = 0; idx < windows.size(); idx++) {

		if (windows[idx].get() == window) {

			// Не будем переставлять самое первое окно
			if (idx == topWindowIdx) {
				window->setActive(true);
				return;
			}

			// Деактивируем старое окно и активируем найденное
			topWindow->setActive(false);
			window->setActive(true);

			// Переставляем найденное окно в начало списка для корректной отрисовки
			std::rotate(windows.begin(), windows.begin() + idx, windows.begin() + idx + 1);
		}
	}
}

void WindowManager::layout(Canvas& canvas)
{
	Rect2i screenRect = canvas.getViewport();

	for (auto& window : windows) {
		window.get()->layout(screenRect);
	}
}

void WindowManager::draw(Canvas& canvas)
{
	// Рисуем окна от дальних к ближним
	for (auto iter = windows.rbegin(); iter != windows.rend(); iter++) {
		iter->get()->draw(canvas);
	}
}