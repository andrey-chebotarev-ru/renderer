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


	button1->setAlign(HAlignment::Center, VAlignment::Center);

	button1->onClick = [&]() {
		if (onButton1Click) {
			onButton1Click();
		}
	};

	//button1->widthMode = SizeMode::Fill;

	button2 = createButton(
		"Button 2"
	);

	button2->setAlign(HAlignment::Center, VAlignment::Center);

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


	container->widthMode = SizeMode::Fill;
	container->heightMode = SizeMode::Fill;


	Cell* cell1 = createCell(button1);
	cell1->setWeight(0.2);

	Cell* cell2 = createCell(button2);
	cell2->setWeight(0.8);


	container->addCell(cell1);
	container->addCell(cell2);

	addWidget(container);
	//setTitle("First");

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