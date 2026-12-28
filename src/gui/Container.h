#pragma once

#include "Widget.h"

class Container : public Widget
{
public:
	using Widget::Widget;

	void init();

protected:

	Size2i measureContent() override;
	void arrangeChildren() override;

	void drawContent(Canvas& canvas, int width, int height) override;


private:

};