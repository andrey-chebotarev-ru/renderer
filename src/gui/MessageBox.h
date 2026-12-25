#pragma once

#include "common/Rect.h"
#include "common/Timer.h"

#include "renderer/Canvas.h"

#include "GuiManager.h"

#include "Window.h"
#include "Button.h"
#include "Label.h"

class MessageBox : public Window
{
public:
	using Window::Window;

	void init(const std::string& message);

	std::function<void()> onButtonClick;

private:

	const std::string message;


	Label* messageLabel;
	Button* button;
};