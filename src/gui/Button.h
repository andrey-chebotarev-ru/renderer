#pragma once

#include "Widget.h"

class Button : public Widget
{
public:
	using Widget::Widget;
	
	void init(const std::string& caption);

	std::string caption;

	std::function<void()> onClick;

protected:

	void drawContent(Canvas& canvas, int width, int height) override;
	
	void onMouseButtonDown(int x, int y) override;
	void onMouseButtonUp(int x, int y) override;
	void onMouseEnter() override;
	void onMouseLeave() override;

private:
	bool pressed = false;
};