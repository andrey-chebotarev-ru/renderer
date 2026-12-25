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

	void setScreenRect(const Rect2i& screenRect) {
		windowManager.setScreenRect(screenRect);
	}

	template<typename T, typename... Args>
	T* createWindow(const Rect2i& rect, const std::string& title, Args&&... args)
	{
		T* ptr = windowManager.create<T>(
			rect,
			title,
			font
		);

		ptr->init(std::forward<Args>(args)...);

		return ptr;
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

	void beginWindowResize(Window* window, uint8_t edge, int x, int y);
	void updateWindowSize(Window* window, uint8_t edge, int x, int y);
	void endWindowResize(int x, int y);
};