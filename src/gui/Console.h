#pragma once

#include "common/Rect.h"
#include "common/Timer.h"

#include "renderer/Canvas.h"

#include "GuiManager.h"

#include "Window.h"
#include "Button.h"

class Console
{
public:

	explicit Console(TextStyle style);

	GUIManager& getManager() {
		return manager;
	}

	void input(const std::string& text);
	void backspace();
	void update(Canvas& canvas, int mouseX, int mouseY);

private:

	const TextStyle style;

	std::string inputText;

	GUIManager manager;

	Window window;
	Button buttons[2];
};