#pragma once

#include "common/Rect.h"
#include "common/Timer.h"

#include "renderer/Canvas.h"

#include "Window.h"
#include "Container.h"

class Button;
class Label;
class TextInput;

class ConsoleWindow : public Window
{
public:
	using Window::Window;

	void init();

	void input(const std::string& text);
	void backspace();

	std::function<void()> onButton1Click;
	std::function<void()> onButton2Click;

private:

	std::string inputText;

	Button* button1 = nullptr;
	Button* button2 = nullptr;
	TextInput* textInput = nullptr;
	HContainer* hContainer = nullptr;
	VContainer* vContainer = nullptr;
};