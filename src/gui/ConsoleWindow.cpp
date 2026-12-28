#include "ConsoleWindow.h"
#include "Button.h"
#include "Label.h"
#include "TextInput.h"
#include "Container.h"

#include "common/Debug.h"

void ConsoleWindow::init()
{
	button1 = createButton(
		"Button 1"
	);


	button1->setAlign(HAlignment::Left, VAlignment::Top);

	button1->onClick = [&]() {
		if (onButton1Click) {
			onButton1Click();
		}
	};

	button1->widthMode = SizeMode::Fill;

	button2 = createButton(
		"Button 2"
	);

	//button2->setAlign(HAlignment::Right, VAlignment::Bottom);

	//button2->widthMode = SizeMode::Fill;

	button2->onClick = [&]() {
		if (onButton2Click) {
			onButton2Click();
		}
	};

	textInput = createTextInput(
		"test test test test test test test"
	);

	container = createWidget<Container>();

	container = createWidget<Container>();

	container->widthMode = SizeMode::Fill;

	container->addChild(button1);
	container->addChild(button2);

	addWidget(container);
	setTitle("First");

	//addWidget(button1);
	//addWidget(button2);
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