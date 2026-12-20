#include "Console.h"
#include "common/Debug.h"

Console::Console(TextStyle style)
	: style(style), buttons{ { style },{ style } }, window(600, 500, style)
{
	manager.addToScreen(300, 100, &window);

	buttons[0].setSize(100, 40);
	buttons[0].caption = "Button 1";

	buttons[0].onClick = []() {
		Debug::print("Button 1 click");
		};

	buttons[1].setSize(100, 40);
	buttons[1].caption = "Button 2";

	buttons[1].onClick = []() {
		Debug::print("Button 2 click");
		};

	window.setTitle("First window");

	window.addWidget(100, 150, &buttons[0]);
	window.addWidget(230, 150, &buttons[1]);
}

void Console::input(const std::string& text)
{
	for (unsigned char ch : text) {
		if (ch >= 32 && ch <= 126) {
			inputText.push_back(char(ch));
		}
	}
}

void Console::backspace()
{
	if (!inputText.empty()) {
		inputText.pop_back();
	}
}

void Console::update(Canvas& canvas, int mouseX, int mouseY)
{
	manager.update(canvas, mouseX, mouseY);
}