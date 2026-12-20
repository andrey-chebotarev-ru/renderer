#include "Button.h"

Button::Button(const TextStyle& textStyle)
	: textStyle(textStyle)
{
	showBorder = true;
	showBackground = true;

	backgroundColor = buttonBackgroundColor;

	border.setColor(borderColorLight, borderColorDark);

	padding.left = 5;
	padding.right = 5;
	padding.top = 5;
	padding.bottom = 5;

	this->textStyle.color = Color::black;
	this->textStyle.outline = buttonBackgroundColor;
}

void Button::drawContent(Canvas& canvas, int width, int height)
{
	int textWidth = calculateTextWidth(caption, textStyle.font);
	int textHeight = textStyle.font.charHeight;

	int centerX = width / 2;
	int centerY = height / 2;

	canvas.drawText(caption, centerX - textWidth / 2, centerY - textHeight / 2, textStyle);
}

void Button::onMouseButtonDown(int x, int y)
{
	border.setColor(borderColorDark, borderColorLight);
}

void Button::onMouseButtonUp(int x, int y)
{
	border.setColor(borderColorLight, borderColorDark);
}