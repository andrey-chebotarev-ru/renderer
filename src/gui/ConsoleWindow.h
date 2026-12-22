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

	explicit ConsoleWindow(const Font& font);

	void input(const std::string& text);
	void backspace();

private:

	const Font& font;

	std::string inputText;

	Button buttons[2];
};