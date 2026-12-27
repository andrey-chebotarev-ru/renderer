#include "Window.h"
#include "Button.h"

#include "Label.h"

#include "common/Debug.h"

void Button::init(const std::string& caption)
{
	this->caption = caption;

	showBackground = true;
	backgroundColor = buttonBackgroundColor;

	setDefaultBorder();

	label = window.createLabel(
		Rect2i(0, 0, 20, 20),
		caption
	);

	label->setAlign(HAlignment::Center, VAlignment::Center);
	label->mouseTransparent = true;

	addChild(label);

	padding.set(5);
}

Size2i Button::measureContent()
{
	label->measure();

	return label->getMeasuredSize();
}

void Button::drawContent(Canvas& canvas, int width, int height)
{
	int textWidth = calculateTextWidth(caption, font);
	int textHeight = font.charHeight;

	
	label->setSize(textWidth, textHeight);

	//label->draw(canvas);
}

void Button::onMouseButtonDown(int x, int y)
{
	setInvertedBorder();

	pressed = true;
}

void Button::onMouseButtonUp(int x, int y)
{
	setDefaultBorder();

	pressed = false;
	
	if (onClick && pointInside(x, y)) {
		onClick();
	}
}

void Button::onMouseEnter()
{
	if (pressed) {
		setInvertedBorder();
	}
}

void Button::onMouseLeave()
{
	if (pressed) {
		setDefaultBorder();
	}
}