#include "MessageBox.h"
#include "common/Debug.h"

void MessageBox::init(const std::string& message)
{
	messageLabel = createLabel(
		Rect2i(0, 0, 10, 10)
	);

	messageLabel->setText(message);

	button = createButton(
		Rect2i(0, 0, 70, 40),
		"OK"
	);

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
