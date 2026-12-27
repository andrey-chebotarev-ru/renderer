#include "ConsoleWindow.h"
#include "Button.h"
#include "Label.h"
#include "TextInput.h"
#include "common/Debug.h"

void ConsoleWindow::init()
{
	button1 = createButton(
		Rect2i(Rect2i(0, 0, 100, 40)),
		"Button 1"
	);

	button1->setAlign(HAlignment::Right, VAlignment::Bottom);

	button1->onClick = [&]() {
		if (onButton1Click) {
			onButton1Click();
		}
	};

	button2 = createButton(
		Rect2i(Rect2i(0, 0, 100, 40)),
		"Button 2"
	);

	button2->setAlign(HAlignment::Left, VAlignment::Bottom);

	button2->onClick = [&]() {
		if (onButton2Click) {
			onButton2Click();
		}
	};

	textInput = createTextInput(
		Rect2i(100, 10, 50, 50),
		"test test test"
	);



	setTitle("First window");

	addWidget(button1);
	addWidget(button2);
	//addWidget(textInput);

	Window::init();
}

void ConsoleWindow::input(const std::string& text)
{
	for (unsigned char ch : text) {
		if (ch >= 32 && ch <= 126) {
			inputText.push_back(char(ch));
		}
	}
}

void ConsoleWindow::backspace()
{
	if (!inputText.empty()) {
		inputText.pop_back();
	}
}