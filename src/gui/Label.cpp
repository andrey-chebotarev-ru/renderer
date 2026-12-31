#include "Label.h"

void Label::init()
{
	setBackgroundEnabled(false);

	border.setSize(0);

	setTextColor(Color::black);
	setTextOutlineEnabled(false);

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