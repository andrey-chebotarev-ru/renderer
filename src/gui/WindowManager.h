#pragma once

#include "Window.h"

constexpr int topWindowIdx = 0;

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

		setFocus(ptr);
		
		return ptr;
	}

	Window* activate(int x, int y);

	void setFocus(Window* window);

	void layout(Canvas& canvas);

	void draw(Canvas& canvas);

private:

	std::vector<std::unique_ptr<Window>> windows;
};