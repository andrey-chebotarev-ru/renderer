#pragma once

#include "Widget.h"

class Button : public Widget
{
public:

	Button(const TextStyle& textStyle);
	
	void onMouseButtonDown(int x, int y) override;
	void onMouseButtonUp(int x, int y) override;

	std::string caption;

protected:

	void drawContent(Canvas& canvas, int width, int height) override;
	
private:

	TextStyle textStyle;
};