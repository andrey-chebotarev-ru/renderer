#pragma once

#include "Window.h"

constexpr int invalidWindowIdx = -1;

class GUIManager;

class WindowManager
{
public:

	explicit WindowManager(GUIManager& guiManager);

	template<typename T>
	T* create(const Rect2i& rect, const std::string& title, const Font& font)
	{
		static_assert(std::is_base_of_v<Window, T>);

		auto window = std::make_unique<T>(
			*this,
			rect,
			title,
			font
		);

		T* ptr = window.get();
		
		windows.push_back(std::move(window));

		return ptr;
	}

	GUIObject hoverTest(int x, int y) const;

	int getWindowIdx(const Window* window);

	Window* getTopWindow() const;

	Window* getCurrentWindow() const;

	Rect2i getScreenRect() const {
		return screenRect;
	}

	void setScreenRect(const Rect2i& screenRect) {
		this->screenRect = screenRect;
	}

	void setFocus(Window* window);
	void removeFocus();

	void layout(Canvas& canvas);

	void draw(Canvas& canvas);

	bool showWindow(Window* window);
	bool hideWindow(Window* window);

	bool closeWindow(Window* window);

private:

	Rect2i screenRect;

	std::vector<std::unique_ptr<Window>> windows;
	std::vector<Window*> visibleWindows;

	Window* currentWindow = nullptr;

	GUIManager& guiManager;
};