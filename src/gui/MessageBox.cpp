#include "MessageBox.h"
#include "common/Debug.h"

void MessageBox::init()
{
	messageLabel = createLabel();

	button = createButton("OK");
	button->setPos(0, 10);
	button->setAlign(HAlignment::Center, VAlignment::Center);

	button->onClick = [&]() {
		if (onButtonClick) {
			onButtonClick();
		}
	};

	updateLayout = [&]()
		{
			//button->setPos(0, 0, HAlignment::Center, VAlignment::Center);
		};

	addWidget(messageLabel);
	addWidget(button);
}
