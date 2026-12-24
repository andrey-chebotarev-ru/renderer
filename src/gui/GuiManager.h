#pragma once



#include "Widget.h"
#include "WindowManager.h"

class GUIManager
{
public:

	explicit GUIManager(const Font& font);

	struct MouseCapture
	{
		HitTestResult target;
		
		Rect2i initialRect;

		int startX = 0;
		int startY = 0;

		bool active = false;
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

	bool showWindow(Window* window);
	bool hideWindow(Window* window);

	bool closeWindow(Window* window);

	void setFocus(Window* window);

private:

	WindowManager windowManager;

	Window* currentWindow = nullptr;
	Widget* hoveredWidget = nullptr;

	MouseCapture mouseCapture;

	const Font& font;

	void updateHover(Widget* widget);
	void trackMouse(int x, int y);

	void captureWidget(Widget* widget, int x, int y);
	void uncaptureWidget(Widget* widget, int x, int y);

	void beginWindowDrag(Window* window, int x, int y);
	void updateWindowPos(Window* window, int x, int y);
	void endWindowDrag(int x, int y);
};