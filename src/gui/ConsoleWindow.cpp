#include "ConsoleWindow.h"
#include "common/Debug.h"

ConsoleWindow::ConsoleWindow(GUIManager& guiManager, const Font& font)
	: buttons{ { font },{ font } }, Window(600, 600, guiManager, font)
{
	buttons[0].setSize(100, 40);
	buttons[0].caption = "Button 1";

	buttons[0].onClick = [&]() {
		if (onButton1Click) {
			onButton1Click();
		}
	};

	buttons[1].setSize(100, 40);
	buttons[1].caption = "Button 2";

	buttons[1].onClick = [&]() {
		if (onButton2Click) {
			onButton2Click();
		}
	};

	setTitle("First window");

	addWidget(0, 0, &buttons[0], HAlignment::Right, VAlignment::Bottom);
	//addWidget(230, 150, &buttons[1]);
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