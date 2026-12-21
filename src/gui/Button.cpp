#include "Button.h"

Button::Button(const Font& font)
	: font(font), Widget(WidgetType::Button)
{
	showBackground = true;
	backgroundColor = buttonBackgroundColor;

	border.setSize(1);
	border.setColor(borderColorLight, borderColorDark);

	padding.left = 5;
	padding.right = 5;
	padding.top = 5;
	padding.bottom = 5;
}

void Button::drawContent(Canvas& canvas, int width, int height)
{
	int textWidth = calculateTextWidth(caption, font);
	int textHeight = font.charHeight;

	int centerX = width / 2;
	int centerY = height / 2;

	TextStyle textStyle = {
		.font = font,
		.color = Color::black,
		.outline = buttonBackgroundColor
	};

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