#pragma once

#include "Widget.h"

class Cell;

class Container : public Widget
{
public:
	using Widget::Widget;

	void init();

	void addCell(Cell* cell);

protected:

	Size2i measureContent() override;
	void arrangeChildren() override;

	void drawContent(Canvas& canvas, int width, int height) override;

private:

	using Widget::addChild;

	std::vector<Rect2i> cellRects;
};