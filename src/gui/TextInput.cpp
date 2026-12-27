#include "TextInput.h"

void TextInput::init(const std::string& text)
{
	showBackground = true;
	backgroundColor = Color::white;

	setDefaultBorder();

	setAlign(HAlignment::Left, VAlignment::Center);

	setText(text);
}

void TextInput::drawContent(Canvas& canvas, int width, int height)
{
	// Для measure
	int textWidth = calculateTextWidth(text, font);
	int textHeight = font.charHeight;

	int x = 0;

	if (textWidth > width) {
		x = width - textWidth;
	}

	canvas.drawText(text, x, 0, font, textStyle);
}