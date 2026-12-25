#include "Label.h"

void Label::init(const std::string& text)
{
	this->text = text;

	showBackground = false;
	setSize(10, 10);
	//mouseTransparent = true;
}

void Label::drawContent(Canvas& canvas, int width, int height)
{
	int textWidth = calculateTextWidth(text, font);
	int textHeight = font.charHeight;

	setSize(textWidth, textHeight);

	TextStyle textStyle = {
		.font = font,
		.color = Color::black,
		.drawOutline = false
	};

	canvas.drawText(text, 0, 0, textStyle);
}