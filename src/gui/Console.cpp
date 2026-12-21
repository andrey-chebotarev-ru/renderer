#include "Console.h"
#include "common/Debug.h"

ConsoleWindow::ConsoleWindow(const Font& font)
	: buttons{ { font },{ font } }, Window(600, 600, font), font(font)
{
	buttons[0].setSize(100, 40);
	buttons[0].caption = "Button 1";

	buttons[0].onClick = [&]() {
		setActive(true);
		};

	buttons[1].setSize(100, 40);
	buttons[1].caption = "Button 2";

	buttons[1].onClick = [&]() {
		setActive(false);
		};

	setTitle("First window");
	setActive(true);

	addWidget(100, 150, &buttons[0]);
	addWidget(230, 150, &buttons[1]);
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