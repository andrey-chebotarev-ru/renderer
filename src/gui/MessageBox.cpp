#include "MessageBox.h"
#include "common/Debug.h"

void MessageBox::init(const std::string& message)
{
	messageLabel = createLabel(
		Rect2i(0, 0, 10, 10),
		message
	);

	button = createButton(
		Rect2i(0, 0, 70, 40),
		"OK"
	);

	button->onClick = [&]() {
		if (onButtonClick) {
			onButtonClick();
		}
	};

	addWidget(0, 0, messageLabel);
	addWidget(60, 20, button);
}
