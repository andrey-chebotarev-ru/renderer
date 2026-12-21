#pragma once



#include "Widget.h"
#include "Window.h"

class GUIManager
{
public:

	explicit GUIManager(const Font& font);

	// Выбранный мышью виджет
	struct CapturedWidget
	{
		Widget* widget = nullptr;

		// Чтобы отправить событие только один раз
		enum State {
			UP,
			DOWN
		};

		State state = UP;

		int offsetX = 0;
		int offsetY = 0;
	};

	template<typename T, typename... Args>
	T* createWindow(Args&&... args)
	{
		static_assert(std::is_base_of_v<Window, T>);

		auto window = std::make_unique<T>(
			std::forward<Args>(args)...
		);

		T* ptr = window.get();

		windows.push_back(std::move(window));

		currentWindow = ptr;

		return ptr;
	}

	void mouseEvent(int x, int y, bool down);

	void update(Canvas& canvas, int mouseX, int mouseY);

private:

	CapturedWidget capturedWidget;

	const Font& font;

	Window* currentWindow = nullptr;

	std::vector<std::unique_ptr<Window>> windows;
};