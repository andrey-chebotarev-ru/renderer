#include "ConsoleWindow.h"

#include "Button.h"
#include "Label.h"
#include "TextInput.h"

#include "common/Debug.h"

void ConsoleWindow::init()
{
	button1 = createButton(
		"Button 1"
	);

	button2 = createButton(
		"Button 2"
	);

	textInput = createTextInput(
		"Test"
	);

	textInput->setAlign(HAlignment::Center, VAlignment::Center);
	textInput->setWidthMode(SizeMode::Fill);

	button1->setAlign(HAlignment::Center, VAlignment::Bottom);

	button1->onClick = [&]() {
		if (onButton1Click) {
			onButton1Click();
		}
	};

	//button1->widthMode = SizeMode::Fill;

	

	button2->setAlign(HAlignment::Center, VAlignment::Bottom);

	//button2->widthMode = SizeMode::Fill;

	button2->onClick = [&]() {
		if (onButton2Click) {
			onButton2Click();
		}
	};


	vContainer = createWidget<VContainer>();
	vContainer->setSizeMode(SizeMode::Fill, SizeMode::Fill);


	hContainer = createWidget<HContainer>();
	hContainer->setSizeMode(SizeMode::Fill, SizeMode::Fill);

	Cell* hCell1 = hContainer->createCell(nullptr);
	hCell1->setWeight(1);
	hCell1->setHeightMode(SizeMode::Fill);

	Cell* hCell2 = hContainer->createCell(button1);
	hCell2->setWeight(0);
	hCell2->setHeightMode(SizeMode::Fill);

	Cell* hCell3 = hContainer->createCell(button2);
	hCell3->setWeight(0);
	hCell3->setHeightMode(SizeMode::Fill);

	Cell* vCell1 = vContainer->createCell(textInput);
	vCell1->setWeight(0.2);

	Cell* vCell2 = vContainer->createCell(hContainer);
	vCell2->setWeight(0.8);

	addWidget(vContainer);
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