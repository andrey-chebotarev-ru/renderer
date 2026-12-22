#pragma once



#include "Widget.h"
#include "WindowManager.h"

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
		return windowManager.create<T>(
			std::forward<Args>(args)...
		);
	}

	void mouseEvent(int x, int y, bool down);

	void update(Canvas& canvas, int mouseX, int mouseY);

private:

	WindowManager windowManager;
	CapturedWidget capturedWidget;

	Window* currentWindow = nullptr;

	const Font& font;
};