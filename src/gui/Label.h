#pragma once

#include "Widget.h"

class Label : public Widget
{
public:
	using Widget::Widget;

	void init(const std::string& text);

	std::string text;

protected:

	void drawContent(Canvas& canvas, int width, int height) override;

private:
	
};