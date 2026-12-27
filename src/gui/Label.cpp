#include "Label.h"

void Label::init(const std::string& text)
{
	showBackground = false;

	border.setSize(0);

	TextStyle textStyle = {
		.color = Color::black,
		.drawOutline = false
	};

	setTextStyle(textStyle);

	setText(text);
}

Size2i Label::measureContent()
{
	return Size2i(
		calculateTextWidth(text, font),
		font.charHeight
	);
}

void Label::drawContent(Canvas& canvas, int width, int height)
{
	canvas.drawText(text, 0, 0, font, textStyle);
}