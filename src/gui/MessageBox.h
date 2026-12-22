#pragma once

#include "common/Rect.h"
#include "common/Timer.h"

#include "renderer/Canvas.h"

#include "GuiManager.h"

#include "Window.h"
#include "Button.h"

class MessageBox : public Window
{
public:

	explicit MessageBox(const Font& font, const std::string& title, const std::string& message);

private:

	const Font& font;

	const std::string title;
	const std::string message;

	Button button;
};