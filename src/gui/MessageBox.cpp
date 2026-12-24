#include "MessageBox.h"
#include "common/Debug.h"

MessageBox::MessageBox(GUIManager& guiManager, const Font& font, const std::string& title, const std::string& message)
	: button(font), Window(300, 100, guiManager, font), font(font), title(title), message(message)
{
	button.setSize(70, 40);
	button.caption = "OK";

	button.onClick = [&]() {
		if (onButtonClick) {
			onButtonClick();
		}
	};

	setTitle(title);

	addWidget(60, 20, &button);
}
