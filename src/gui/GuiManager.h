#pragma once

#include "Widget.h"
#include "WindowManager.h"
#include "GUIObject.h"

class GUIManager
{
public:

	explicit GUIManager(const Font& font);

	struct MouseCapture
	{
		GUIObject target; // Захваченный мышью объект
		
		Rect2i initialRect;

		int startX = 0;
		int startY = 0;

		bool active = false;
	};

	struct Focus
	{
		Window* window = nullptr;
		Widget* widget = nullptr;
	};

	void setScreenRect(const Rect2i& screenRect) {
		windowManager.setScreenRect(screenRect);
	}

	template<typename T, typename... Args>
	T* createWindow(const std::string& title, Args&&... args)
	{
		T* ptr = windowManager.create<T>(
			font
		);

		ptr->init(std::forward<Args>(args)...);
		ptr->setTitle(title);
		ptr->adjustSize();
		ptr->layout();

		return ptr;
	}

	void mouseEvent(int x, int y, bool down);

	void update(Canvas& canvas, int mouseX, int mouseY, bool debugMode = false);

	bool showWindow(Window* window);
	bool hideWindow(Window* window);

	bool closeWindow(Window* window);

	void setFocus(Window* window);

	void textInput(const std::string& text);

	void keyDown(Key key);

	std::function<void(uint8_t edge)> setCursor;

private:

	WindowManager windowManager;

	GUIObject currentObject; // Объект GUI, который в данный момент находится под курсором

	GUIObject focus; // Объект, который в данный момент находится в фокусе (не используется, владелец фокуса - window manager)

	MouseCapture mouseCapture;

	const Font& font;

	void updateHover(const GUIObject& hover);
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