#include "ConsoleWindow.h"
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

	button2->onClick = [&]() {
		if (onButton2Click) {
			onButton2Click();
		}
	};

	setTitle("First window");

	addWidget(button1);
	//addWidget(230, 150, &buttons[1]);

	/*
	updateLayout = [&]()
		{
			button1->setPos(0, 0, HAlignment::Right, VAlignment::Bottom);
		};
		*/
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