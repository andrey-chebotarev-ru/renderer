#pragma once

#include "Widget.h"

class Button : public Widget
{
public:

	Button(const Font& font);
	
	void onMouseButtonDown(int x, int y) override;
	void onMouseButtonUp(int x, int y) override;

	std::string caption = "";

protected:

	void drawContent(Canvas& canvas, int width, int height) override;
	
private:

	const Font& font;
};