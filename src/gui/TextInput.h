#pragma once

#include "Widget.h"

class TextInput : public Widget
{
public:
	using Widget::Widget;

	void init();

	void setText(const std::string& text) {
		this->text = text;
	}

	void onSetFocus() override;
	void onRemoveFocus() override;
	void onKeyDown(Key key) override;
	void onTextInput(uint8_t ch) override;

protected:

	Size2i measureContent() override;
	void drawContent(Canvas& canvas, int width, int height) override;

private:

	std::string text;
	bool inFocus = false;
};