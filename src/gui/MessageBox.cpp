#include "MessageBox.h"
#include "common/Debug.h"

MessageBox::MessageBox(const Font& font, const std::string& title, const std::string& message)
	: button(font), Window(300, 100, font), font(font), title(title), message(message)
{
	button.setSize(70, 40);
	button.caption = "OK";

	button.onClick = [&]() {
		};

	setTitle(title);

	addWidget(60, 20, &button);
}
