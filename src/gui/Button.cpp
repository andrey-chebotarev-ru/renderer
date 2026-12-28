#include "Window.h"
#include "Button.h"

#include "Label.h"

#include "common/Debug.h"

void Button::init()
{
	showBackground = true;
	backgroundColor = buttonBackgroundColor;

	setDefaultBorder();

	label = window.createLabel();

	label->setAlign(HAlignment::Center, VAlignment::Center);
	label->mouseTransparent = true;

	

	addChild(label);

	padding.set(5);
}

void Button::setText(const std::string& text) {
	label->setText(text);
}

std::string Button::getText() const {
	return label->getText();
}

Size2i Button::measureContent()
{
	label->measure();

	return label->getMeasuredSize();
}

void Button::drawContent(Canvas& canvas, int width, int height)
{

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