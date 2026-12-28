#pragma once

#include "Widget.h"

class Label;

class Button : public Widget
{
public:
	using Widget::Widget;
	
	void init();

	void setText(const std::string& text);

	std::string getText() const;

	std::function<void()> onClick;

protected:

	Size2i measureContent() override;
	void drawContent(Canvas& canvas, int width, int height) override;
	
	void onMouseButtonDown(int x, int y) override;
	void onMouseButtonUp(int x, int y) override;
	void onMouseEnter() override;
	void onMouseLeave() override;

private:

	Label* label = nullptr;

	bool pressed = false;
};