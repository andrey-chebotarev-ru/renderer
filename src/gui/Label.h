#pragma once

#include "Widget.h"

class Label : public Widget
{
public:
	using Widget::Widget;

	void init(const std::string& text);

	void setText(const std::string& text) {
		this->text = text;
	}

protected:

	Size2i measureContent() override;
	void drawContent(Canvas& canvas, int width, int height) override;

private:
	
	std::string text;
};