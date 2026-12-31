#include "TextInput.h"

#include "common/Timer.h"

#include "common/Debug.h"

void TextInput::init()
{
	setBackgroundEnabled(true);
	setBackgroundColor(Color::white);

	setInvertedBorder();

	//setAlign(HAlignment::Left, VAlignment::Center);
	setSizeMode(SizeMode::Fixed, SizeMode::Auto);

	setTextColor(Color::black);
	setTextOutlineEnabled(false);
}

void TextInput::onSetFocus()
{
	inFocus = true;
}

void TextInput::onRemoveFocus()
{
	inFocus = false;
}

void TextInput::onKeyDown(Key key)
{
	if (key == Key::Backspace && !text.empty()) {
		text.pop_back();
	}
}

void TextInput::onTextInput(uint8_t ch)
{
	text.push_back(static_cast<char>(ch));
}

Size2i TextInput::measureContent()
{
	return Size2i(
		getContentRect().w,
		font.charHeight
	);
}

constexpr int caretWidth = 6;
void TextInput::drawContent(Canvas& canvas, int width, int height)
{
	int textWidth = calculateTextWidth(text, font);
	int textHeight = font.charHeight;

	int x = 0;
	int caretX = textWidth;
	if (textWidth + caretWidth > width) {
		x = width - textWidth - caretWidth / 2;
		caretX = caretX = width - caretWidth / 2;
	}


	canvas.drawText(text, x, 0, font, textStyle);

	if (inFocus) {

		uint64_t now = Time::now() / 500;

		if ((now << 64) & 1) {
			canvas.drawVLine(caretX, 2, textHeight - 4, Color::black);
		}

		
	}
}