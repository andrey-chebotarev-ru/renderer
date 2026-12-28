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

	void init();

	void setMessage(const std::string& message) {
		messageLabel->setText(message);
	}

	std::string getMessage() const {
		return messageLabel->getText();
	}

	std::function<void()> onButtonClick;

private:

	const std::string message;


	Label* messageLabel;
	Button* button;
};