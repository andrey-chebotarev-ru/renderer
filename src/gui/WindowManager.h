#pragma once

#include "Window.h"

constexpr int invalidWindowIdx = -1;

// Что под курсором?
enum class HitType
{
	None,			// Пустая область экрана
	Window,			// Пустая область окна
	WindowHeader,	// Заголовок окна
	WindowResize,	// Область изменения размера окна
	Widget			// Виджет
};

// Выбранная для изменения размера окна грань
enum ResizeEdge : uint8_t
{
	None = 0,
	Left = 1,
	Right = 1 << 1,
	Top = 1 << 2,
	Bottom = 1 << 3
};

struct HitTestResult
{
	HitType type = HitType::None;

	uint8_t resizeEdge = ResizeEdge::None; // Грань или угол для изменения размера окна

	Window* window = nullptr; // Указатель на найденное окно
	Widget* widget = nullptr; // Указатель на найденный виджет
};

class WindowManager
{
public:

	template<typename T, typename... Args>
	T* create(Args&&... args)
	{
		static_assert(std::is_base_of_v<Window, T>);

		auto window = std::make_unique<T>(
			std::forward<Args>(args)...
		);

		T* ptr = window.get();

		windows.push_back(std::move(window));

		return ptr;
	}

	HitTestResult hitTest(int x, int y) const;

	int getWindowIdx(const Window* window);

	Window* getTopWindow() const;

	Window* getCurrentWindow() const;

	void setFocus(Window* window);
	void removeFocus();

	void layout(Canvas& canvas);

	void draw(Canvas& canvas);

	bool showWindow(Window* window);
	bool hideWindow(Window* window);

private:

	std::vector<std::unique_ptr<Window>> windows;
	std::vector<Window*> visibleWindows;

	Window* currentWindow = nullptr;
};