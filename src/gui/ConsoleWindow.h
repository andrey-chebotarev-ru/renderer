#pragma once

#include "common/Rect.h"
#include "common/Timer.h"

#include "renderer/Canvas.h"

#include "GuiManager.h"

#include "Window.h"
#include "Button.h"

class ConsoleWindow : public Window
{
public:
	using Window::Window;

	void init(int dummy);

	void input(const std::string& text);
	void backspace();

	std::function<void()> onButton1Click;
	std::function<void()> onButton2Click;

private:

	std::string inputText;

	Button* button1;
	Button* button2;
};